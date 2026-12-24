/**
 * @file power_meter.cpp
 * @brief Classes to handle the hardware side of things of the power meter.
 *
 * @author Jotham Gates and Oscar Varney, MHP
 * @version 0.1.0
 * @date 2024-10-25
 */

#include "power_meter.h"

extern SemaphoreHandle_t serialMutex;
extern PowerMeter powerMeter;

extern TaskHandle_t imuTaskHandle, ledTaskHandle, fancyLedTaskHandle;
extern portMUX_TYPE spinlock;

void LEDs::begin()
{
#if (HW_VERSION != HW_VERSION_VREAR_WHEEL)
    pinMode(PIN_LEDR, OUTPUT);
    pinMode(PIN_LEDG, OUTPUT);
#endif
#ifdef HAS_BLUE_LED
    pinMode(PIN_LEDB, OUTPUT);
#endif
}

void LEDs::setConnState(EnumConnState state)
{
    m_connState = state;
    if (m_taskExists)
    {
        xTaskNotifyGive(ledTaskHandle);
    }
}

#define NOTIFY_DELAY(TIME)                             \
    if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(TIME))) \
    {                                                  \
        powerDown();                                   \
    }

#define NOTIFY_DELAY_RETURN(TIME)                      \
    if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(TIME))) \
    {                                                  \
        powerDown();                                   \
        return;                                        \
    }

void LEDs::setImpendingSleep()
{
    m_sleepPending = true;
    if (m_taskExists)
    {
        xTaskNotifyGive(ledTaskHandle);
    }
}

void LEDs::run()
{
    m_taskExists = true;
    while (true)
    {
        if (m_sleepPending)
        {
#if (HW_VERSION != HW_VERSION_VREAR_WHEEL)
            digitalWrite(PIN_LEDR, HIGH);
            NOTIFY_DELAY(50);
            digitalWrite(PIN_LEDR, LOW);
#endif
            NOTIFY_DELAY(200);
        }
        else
        {
            switch (m_connState)
            {
            case CONN_STATE_ACTIVE:
            case CONN_STATE_DISABLED:
                NOTIFY_DELAY(1000);
                break;
            case CONN_STATE_SHUTTING_DOWN:
#if (HW_VERSION != HW_VERSION_VREAR_WHEEL)
                digitalWrite(PIN_LEDR, HIGH);
#endif
                NOTIFY_DELAY(1000);
                break;
            case CONN_STATE_RECEIVING:
#ifdef HAS_BLUE_LED
                digitalWrite(PIN_LEDB, HIGH);
                NOTIFY_DELAY(4000);
                break;
#endif
            case CONN_STATE_SENDING:
#if (HW_VERSION != HW_VERSION_VREAR_WHEEL)
                digitalWrite(PIN_LEDG, HIGH);
#endif
                NOTIFY_DELAY(4000);
                break;
            case CONN_STATE_CONNECTING_1:
                m_cycleConnConnecting1();
                break;
            case CONN_STATE_CONNECTING_2:
                m_cycleConnConnecting2();
                break;
            }
        }
    }
}

void LEDs::powerDown()
{
    // Normal LEDs
#if (HW_VERSION != HW_VERSION_VREAR_WHEEL)
    digitalWrite(PIN_LEDR, LOW);
    digitalWrite(PIN_LEDG, LOW);
#endif
#ifdef HAS_BLUE_LED
    digitalWrite(PIN_LEDB, LOW);
#endif
}

void LEDs::m_cycleConnConnecting1()
{
#ifdef HAS_BLUE_LED
    digitalWrite(PIN_LEDB, HIGH);
#elif (HW_VERSION != HW_VERSION_VREAR_WHEEL)
    digitalWrite(PIN_LEDG, HIGH);
#endif
    NOTIFY_DELAY_RETURN(50);
#ifdef HAS_BLUE_LED
    digitalWrite(PIN_LEDB, LOW);
#elif (HW_VERSION != HW_VERSION_VREAR_WHEEL)
    digitalWrite(PIN_LEDG, LOW);
#endif
    NOTIFY_DELAY_RETURN(950);
}

void LEDs::m_cycleConnConnecting2()
{
#if (HW_VERSION != HW_VERSION_VREAR_WHEEL)
    digitalWrite(PIN_LEDG, HIGH);
    NOTIFY_DELAY_RETURN(50);
    digitalWrite(PIN_LEDG, LOW);
#endif
    NOTIFY_DELAY_RETURN(450);
}

void taskLED(void *pvParameters)
{
    powerMeter.leds.run();

    // Look pretty in photos
    // digitalWrite(PIN_LEDR, HIGH);
    // digitalWrite(PIN_LEDB, HIGH);
    // digitalWrite(PIN_LEDG, HIGH);
    // powerMeter.sides[SIDE_RIGHT].tempSensor.setLED(true);
    // powerMeter.sides[SIDE_LEFT].tempSensor.setLED(true);
    // while (true)
    // {
    //     delay(1000);
    // }

    // digitalWrite(PIN_LEDR, LOW);
    // digitalWrite(PIN_LEDB, LOW);
    // digitalWrite(PIN_LEDG, LOW);
    // powerMeter.sides[SIDE_RIGHT].tempSensor.setLED(false);
    // powerMeter.sides[SIDE_LEFT].tempSensor.setLED(false);
    // while (true)
    // {
    //     delay(1000);
    // }
}

void PowerMeter::begin()
{
    LOGD("Power", "Starting hardware");
    // Initialise I2C for the temperature sensors
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL, I2C_BUS_FREQ);

    // Start the LEDs now the temperature sensors and their attached LEDs are started.
    leds.begin();

    // Initialise the IMU
#if (HW_VERSION != HW_VERSION_VREAR_WHEEL)
    imuManager.begin();
#endif
}

void PowerMeter::powerDown()
{
    LOGI("Power", "Power down");
    digitalWrite(PIN_AMP_PWDN, LOW);
    digitalWrite(PIN_POWER_SAVE, LOW);
    leds.powerDown();
}

void PowerMeter::powerUp()
{
    LOGI("Power", "Power up");
#if (HW_VERSION != HW_VERSION_VREAR_WHEEL)
    // Start the IMU
    imuManager.startEstimating();
#endif
}

uint32_t PowerMeter::batteryVoltage()
{
    // return analogRead(PIN_BATTERY_VOLTAGE);
#if (HW_VERSION != HW_VERSION_VREAR_WHEEL)
    return (analogRead(PIN_BATTERY_VOLTAGE) * SUPPLY_VOLTAGE * VOLTAGE_DIVIDER_RATIO) >> 12;
#else
    return 0;
#endif
}

void debugMemory()
{
    SERIAL_TAKE();
    log_printf("Free memory: %lu\n", esp_get_free_heap_size());
    log_printf("  - IMU:  %lu\n", uxTaskGetStackHighWaterMark(imuTaskHandle));
    log_printf("  - XMas: %lu\n", uxTaskGetStackHighWaterMark(fancyLedTaskHandle));
    log_printf("  - This: %lu\n", uxTaskGetStackHighWaterMark(NULL));
    SERIAL_GIVE();
}
