/**
 * @file power-meter-code.ino
 * @brief Main file for a cycling power meter.
 *
 *
 * @author Jotham Gates and Oscar Varney, MHP
 * @version 0.1.0
 * @date 2024-10-01
 */
#include <Arduino.h>
#include "defines.h"
#include "src/power_meter.h"
#include "src/rear_wheel_link.h"
#include "src/states.h"
#include "src/lights.h"


SemaphoreHandle_t serialMutex, ledWiFiMutex;
TaskHandle_t imuTaskHandle, lowSpeedTaskHandle, connectionTaskHandle, ledTaskHandle, fancyLedTaskHandle;
portMUX_TYPE spinlock = portMUX_INITIALIZER_UNLOCKED;

// Main states for the state machine.
extern StateSleep sleepState;
StateFlatBattery flatState;
StateActive activeState(sleepState, flatState);
StateSleep sleepState(activeState);

PowerMeter powerMeter;

void setup()
{
#if (HW_VERSION != HW_VERSION_VREAR_WHEEL)
    pinMode(PIN_LEDR, OUTPUT);
    digitalWrite(PIN_LEDR, HIGH);
#endif
    // Initialise mutexes
    serialMutex = xSemaphoreCreateMutex(); // Needs to be created before logging anything.
    ledWiFiMutex = xSemaphoreCreateMutex();
    Serial.begin(SERIAL_BAUD); // Already running from the bootloader.
    Serial.setTimeout(30000);
    LOGI("Setup", "MHP Power meter " SW_VERSION ", " HW_VERSION_STR ". Compiled " __DATE__ ", " __TIME__);

    delay(50); // Help the temp sensors start?
    // LEDs (important to get the task started early).
    xTaskCreatePinnedToCore(
        taskLED,
        "LED",
        2048,
        NULL,
        1,
        &ledTaskHandle,
        1);
    delay(50); // Avoid race conditions and maybe help temp sensors start correctly?

    // Start the hardware.
    powerMeter.begin();
    
    pinMode(PIN_BOOT, INPUT);

    // xTaskCreatePinnedToCore(
    //     taskConnection,
    //     "Connection",
    //     9000,
    //     connectionBasePtr,
    //     1,
    //     &connectionTaskHandle,
    //     1);
    // TODO: Avoid race condition where the task handle is not initialised to enable or disable the connection.
    delay(100); // Very dodgy way to make sure the condition is avoided.

    // Start tasks
    // TODO: Determine RAM allocations

#if (HW_VERSION != HW_VERSION_VREAR_WHEEL)
    // Low speed and communications need to have started before IMU.
    xTaskCreatePinnedToCore(
        taskIMU,
        "IMU",
        4096,
        NULL,
        3, // Make this a higher priority than other tasks.
        &imuTaskHandle,
        0); // Pin to core 0 so that we don't miss interrupts when updating the LEDs.
#endif
        delay(100);

    // Fancy Christmas lights task.
    xTaskCreatePinnedToCore(
        taskChristmasLeds,
        "Christmas",
        4096,
        NULL,
        2,
        &fancyLedTaskHandle,
        1);
    RearWheelLink::begin();
    delay(100);
}

void loop()
{
    // Run the state machine
    runStateMachine("Main States", &activeState);
}