#include "rear_wheel_link.h"
#define KEY "CCL"
#include "power_meter.h"
#include "lights.h"
extern PowerMeter powerMeter;
extern portMUX_TYPE spinlock;
extern SemaphoreHandle_t serialMutex, ledWiFiMutex;

namespace RearWheelLink
{
    LinkData linkData;
    uint32_t m_receiveTime;
}

void RearWheelLink::begin()
{
    xTaskCreatePinnedToCore(m_run, KEY, 4096, nullptr, 1, nullptr, 0); // Not all that critical.
}

void RearWheelLink::m_send()
{
    m_getData();
    // xSemaphoreTake(ledWiFiMutex, portMAX_DELAY);
    const uint8_t peerAddress[6] = CHASE_CAR_UNIT_MAC;
    esp_err_t result = esp_now_send(peerAddress, (uint8_t *)&linkData, sizeof(linkData));
    if (result != ESP_OK)
    {
        LOGE(KEY, "Couldn't send message (%d)", result);
    }
    // xSemaphoreGive(ledWiFiMutex);
}

void RearWheelLink::m_getData()
{
#if (HW_VERSION != HW_VERSION_VREAR_WHEEL)
    taskENTER_CRITICAL(&spinlock);
    Matrix<2, 1, float> state = powerMeter.imuManager.kalman.getState();
    taskEXIT_CRITICAL(&spinlock);
    linkData.position = state(0, 0);
    linkData.velocity = state(1, 0);
#endif
    linkData.pattern = christmasLeds.activePattern;
}

void RearWheelLink::m_run(void *pvParameters)
{
    WiFi.mode(WIFI_STA);

    // Put into long range mode: https://esp32.com/viewtopic.php?t=33291
    esp_err_t result;
    result = esp_wifi_set_protocol(WIFI_IF_STA, WIFI_PROTOCOL_LR | WIFI_PROTOCOL_11B | WIFI_PROTOCOL_11G | WIFI_PROTOCOL_11N);
    if (result)
    {
        LOGW(KEY, "Failed to set WiFi STA mode: 0x%04x.", result);
    }
    result = esp_wifi_set_protocol(WIFI_IF_AP, WIFI_PROTOCOL_LR | WIFI_PROTOCOL_11B | WIFI_PROTOCOL_11G | WIFI_PROTOCOL_11N);
    if (result)
    {
        LOGW(KEY, "Failed to set WiFi AP mode: 0x%04x.", result);
    }
    if (esp_now_init() != ESP_OK)
    {
        LOGE(KEY, "Error initialising ESP-NOW");
        return;
    }

    esp_wifi_set_max_tx_power(20);

    // Don't really care if the chase car is within range at this point.
    // esp_now_register_send_cb(esp_now_send_cb_t(OnDataSent));

#if (HW_VERSION != HW_VERSION_VREAR_WHEEL)
    esp_now_peer_info_t peerInfo = {
        .peer_addr = CHASE_CAR_UNIT_MAC,
        .lmk = {},
        .channel = CHASE_CAR_UNIT_CHANNEL,
        .ifidx = WIFI_IF_STA,
        .encrypt = false,
        .priv = nullptr};
    if (esp_now_add_peer(&peerInfo) != ESP_OK)
    {
        LOGE(KEY, "Error initialising peer");
        return;
    }
#else
    esp_now_register_recv_cb(esp_now_recv_cb_t(m_onReceive));
#endif
    TickType_t lastTime = xTaskGetTickCount();
    while (true)
    {
        vTaskDelayUntil(&lastTime, CHASE_CAR_UPDATE_RATE);
#if (HW_VERSION != HW_VERSION_VREAR_WHEEL)
        m_send();
#endif
    }
}

void RearWheelLink::m_onReceive(const uint8_t *mac_addr, const uint8_t *data, int data_len)
{
    if (data_len == sizeof(LinkData))
    {
        // LOGI(KEY, "Received.");
        // Assume this is a valid message.
        uint32_t now = millis();
        taskENTER_CRITICAL(&spinlock);
        m_receiveTime = now;
        memcpy(&linkData, data, sizeof(linkData));
        taskEXIT_CRITICAL(&spinlock);
        christmasLeds.setPattern(linkData.pattern);
    }
}

void RearWheelLink::extrapolateData(LinkData &data)
{
    uint32_t now = millis();
    taskENTER_CRITICAL(&spinlock);
    float timestep = (now - m_receiveTime) * 1e-3;
    data.pattern = linkData.pattern;
    data.velocity = linkData.velocity;
    data.position = linkData.position + timestep * linkData.velocity;
    taskEXIT_CRITICAL(&spinlock);
}
