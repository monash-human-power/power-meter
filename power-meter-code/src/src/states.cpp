/**
 * @file states.cpp
 * @brief Framework for the state machine.
 *
 * Loosly based on code from the burgler alarm extension of this project:
 * https://github.com/jgOhYeah/BikeHorn
 *
 *
 * @author Jotham Gates and Oscar Varney, MHP
 * @version 0.1.0
 * @date 2024-10-01
 */
#include "states.h"
extern SemaphoreHandle_t serialMutex;

extern PowerMeter powerMeter;

#include "soc/rtc_cntl_reg.h"

State *StateActive::enter()
{
    powerMeter.powerUp();

    // Main housekeeping loop
    while (m_isActive())
    {
        debugMemory();

        // Delay for ~10s whilst checking UI regularly.
        for (int i = 0; i < 100; i++)
        { 
            // If the boot button is pressed, toggle the connection method on next boot.
            if (digitalRead(PIN_BOOT) == LOW)
            {
                reboot(false);
            }

            // Check if we received anything on the serial port and if so, act on it.
            if (Serial && Serial.available())
            {
                char value = Serial.read();
                switch (value)
                {
                case 'r':
                case 'R':
                    // Reboot normally.
                    reboot(false);
                    break;

                case 'p':
                case 'P':
                    // Reboot into download mode.
                    reboot(true);
                    break;

                case 'g':
                case 'G':
                    // Gets the config and prints them.
                    LOGI("Housekeeping", "Config removed.");
                    break;

                case 's':
                case 'S':
                    // Read configs from the serial port and update them.
                    LOGI("Housekeeping", "Config removed.");
                    break;

                case 'f':
                case 'F':
                    // Reset config to defaults.
                    LOGI("Housekeeping", "Config removed.");
                    break;
                
                case 'c':
                case 'C':
                    // Perform offset compensation.
                    LOGI("Housekeeping", "Offset comp. removed.");
                    break;

                default:
                    // Unrecognised, print an unrecognised message and follow on to the help text.
                    LOGW("Housekeeping", "Unrecognised instruction '%c'.", value);
                case 'h':
                case 'H':
                    printHelp();
                }

                // Clear the buffer
                while (Serial.available())
                {
                    Serial.read();
                }
            }

            delay(100);
        }
    }
    return &m_sleepState;
}

bool StateActive::m_isActive()
{
    // Calculate how long it has been since the last rotation.
    LowSpeedData data;
#if (HW_VERSION != HW_VERSION_VREAR_WHEEL)
    powerMeter.imuManager.setLowSpeedData(data);
#endif
    uint32_t duration = (micros() - data.timestamp) / 1000000L;

    // Work out if it has been too long.
    return true;
}

State *StateSleep::enter()
{
    LOGD("Sleep", "Shutting down the hardware");
    powerMeter.leds.setImpendingSleep();
#if (HW_VERSION != HW_VERSION_VREAR_WHEEL)
    powerMeter.imuManager.enableMotion();
#endif
    delay(2000);
    powerMeter.powerDown();
    LOGD("Sleep", "Going to sleep");
#ifdef ACCEL_RTC_CAPABLE
    esp_sleep_enable_ext0_wakeup((gpio_num_t)PIN_ACCEL_INTERRUPT, HIGH);
#else
    LOGE("Sleep", "This hardware version can't accept accelerometer interrupts in sleep mode!");
    esp_sleep_enable_timer_wakeup(20000000); // 20s to simulate
#endif

    // Start deep sleep. The MCU will restart on wake.
    esp_deep_sleep_start();
}

State *StateFlatBattery::enter()
{
    LOGD("Flat", "Shutting down the hardware");
    powerMeter.leds.setImpendingSleep();
#if (HW_VERSION != HW_VERSION_VREAR_WHEEL)
    powerMeter.imuManager.enableMotion(); // TODO: Shutdown entirely.
#endif
    delay(2000);
    powerMeter.powerDown();
    LOGD("Flat", "Going to sleep permenantly");
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_ALL);
    esp_deep_sleep_start();
}

void reboot(bool dfu)
{
    LOGW("Reboot", "About to reboot.");
    powerMeter.powerDown();
    if (dfu)
    {
        LOGW("Reboot", "Will reboot into DFU mode, reset to exit afterwards.");
        REG_WRITE(RTC_CNTL_OPTION1_REG, RTC_CNTL_FORCE_DOWNLOAD_BOOT);
    }

    // Allow plenty of time to shut everything down nicely. Flash the LEDs so it is a bit more obvious.
    for (uint8_t i = 0; i < 25; i++)
    {
#if (HW_VERSION != HW_VERSION_VREAR_WHEEL)
        digitalWrite(PIN_LEDR, HIGH);
        digitalWrite(PIN_LEDG, HIGH);
        delay(100);
        digitalWrite(PIN_LEDR, LOW);
        digitalWrite(PIN_LEDG, LOW);
#endif
        delay(100);
    }

    // Enough warning, should be ok to reboot.
    esp_restart();
}

void runStateMachine(const char *name, State *initial)
{
    // Run the state machine
    while (initial)
    {
        LOGI(name, "Changing state to %s", initial->name);
        initial = initial->enter();
    }

    // Was given a null state, so fall through.
    LOGI(name, "State machine finished.");
}

inline void printHelp()
{
    SERIAL_TAKE();
    log_printf("Usage:\n  - 'r' reboots.\n  - 'p' reboots into DFU mode.\n  - 'g' gets the current config.\n  - 's' sets the latest config.\n  - 'f' removes saved presences so they will be set to defaults on next boot.\n  - 'c' performs offset compensation.\n  - 'h' prints this help message.\n");
    SERIAL_GIVE();
}

State *State::enter()
{
    return nullptr;
}