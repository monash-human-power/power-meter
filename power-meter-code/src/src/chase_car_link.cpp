#include "chase_car_link.h"
#define KEY "CCL"
extern SemaphoreHandle_t serialMutex, ledWiFiMutex;

namespace ChaseCarLink
{
    ChaseCarData chaseCarData;
}

void ChaseCarLink::begin()
{
    xTaskCreatePinnedToCore(m_run, "Chase", 4096, nullptr, 1, nullptr, 0); // Not all that critical.
}

void ChaseCarLink::m_send()
{
    m_getData();
    // xSemaphoreTake(ledWiFiMutex, portMAX_DELAY);
    const uint8_t peerAddress[6] = CHASE_CAR_UNIT_MAC;
    esp_err_t result = esp_now_send(peerAddress, (uint8_t *)&chaseCarData, sizeof(chaseCarData));
    if (result != ESP_OK)
    {
        LOGE(KEY, "Couldn't send message (%d)", result);
    }
    // xSemaphoreGive(ledWiFiMutex);
}

void ChaseCarLink::m_getData()
{
    ++chaseCarData.packetId;
    chaseCarData.time = millis();
    chaseCarData.cardError = true;
}

void ChaseCarLink::m_run(void *pvParameters)
{
    WiFi.mode(WIFI_STA);


    // Put into long range mode: https://esp32.com/viewtopic.php?t=33291
    esp_err_t result;
    result = esp_wifi_set_protocol(WIFI_IF_STA, WIFI_PROTOCOL_LR | WIFI_PROTOCOL_11B | WIFI_PROTOCOL_11G | WIFI_PROTOCOL_11N);
    if (result) {
        LOGW(KEY, "Failed to set WiFi STA mode: 0x%04x.", result);
    }
    result = esp_wifi_set_protocol(WIFI_IF_AP, WIFI_PROTOCOL_LR | WIFI_PROTOCOL_11B | WIFI_PROTOCOL_11G | WIFI_PROTOCOL_11N);
    if (result) {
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

    TickType_t lastTime = xTaskGetTickCount();
    while (true)
    {
        vTaskDelayUntil(&lastTime, CHASE_CAR_UPDATE_RATE);
        m_send();
    }
}