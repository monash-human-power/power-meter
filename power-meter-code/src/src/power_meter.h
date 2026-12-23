/**
 * @file power_meter.h
 * @brief Classes to handle the hardware side of things of the power meter.
 *
 * @author Jotham Gates and Oscar Varney, MHP
 * @version 0.1.0
 * @date 2024-09-28
 */
#pragma once

#include "../defines.h"
#include "imu.h"
#include "data_points.h"

/**
 * @brief Class that manages LEDs.
 *
 */
class LEDs
{
public:
    /**
     * @brief Sets the pins to be outputs correctly.
     *
     */
    void begin();

    /**
     * @brief Sets the current connection state to indicate.
     *
     * @param state the new state to indicate.
     */
    void setConnState(EnumConnState state);

    /**
     * @brief Indicates the power meter will soon sleep.
     *
     */
    void setImpendingSleep();

    /**
     * @brief Runs the task to manage the LEDs.
     *
     */
    void run();

    /**
     * @brief Turns off the LEDs.
     *
     */
    void powerDown();

private:
    /**
     * @brief One round of flashing for connecting.
     *
     */
    void m_cycleConnConnecting1();

    /**
     * @brief One round of flashing for connecting.
     *
     */
    void m_cycleConnConnecting2();

    EnumConnState m_connState;

    bool m_taskExists = false;
    bool m_sleepPending = false;
};

/**
 * @brief Task that controls the LEDs.
 *
 * @param pvParameters
 */
void taskLED(void *pvParameters);

/**
 * @brief Class for interfacing with all strain gauges.
 *
 */
class PowerMeter
{
public:
    /**
     * @brief Construct a new All Strain Gauges object. The left and right strain gauge objects are also initialised.
     *
     */
    PowerMeter() {}

    /**
     * @brief Initialises the power meter hardware.
     *
     */
    void begin();

    /**
     * @brief Puts the strain gauges, amps and other components into low power mode.
     *
     */
    void powerDown();

    /**
     * @brief Starts the strain gauges and amp.
     *
     * After calling this function, wait until data ready goes low before reading data.
     */
    void powerUp();

    /**
     * @brief Calculates the battery voltage.
     *
     * @return uint32_t the battery voltage in mV.
     */
    uint32_t batteryVoltage();

#if (HW_VERSION != HW_VERSION_VREAR_WHEEL)
    /**
     * @brief Keeps a record of the current orientation and speed.
     *
     */
    IMUManager imuManager;
#endif
    /**
     * @brief LEDs on the device.
     *
     */
    LEDs leds;
};

/**
 * @brief Prints memory usage info.
 */
void debugMemory();