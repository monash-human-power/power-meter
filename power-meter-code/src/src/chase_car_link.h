/**
 * @file chase_car_link.h
 * @author Jotham Gates (koyugaDev@gmail.com)
 * @brief
 * @version 0.0.0
 * @date 2026-03-15
 *
 * Some sections of this file are based on the tutorial by Rui Santos & Sara Santos - Random Nerd Tutorials.
 * Complete project details at https://RandomNerdTutorials.com/esp-now-esp32-arduino-ide/
 */
#pragma once
#include "../defines.h"
#include <esp_now.h>
#include <WiFi.h>
#include <esp_wifi.h>

// Chase car unit MAC
#define CHASE_CAR_UNIT_MAC {0x1c, 0xdb, 0xd4, 0xa7, 0x10, 0x9c}
#define CHASE_CAR_UNIT_CHANNEL 1
#define CHASE_CAR_UPDATE_RATE 1000 // Update interval in ms.

// TODO: Shared library / class with the chase car unit.

namespace ChaseCarLink
{
    void begin();

    inline void m_send();
    inline void m_getData();
    void m_run(void *pvParameters);

    struct __attribute__((__packed__)) ChaseCarData
    {
        uint32_t packetId = 0;
        uint32_t time;
        bool cardError;
        bool bleConnected;
        bool gnssValid;
        float gnssSpeed;
        float gnssDistance;
        float gnssMaxSpeed;
        float wheelSpeed;
        float wheelDistance;
        float activeSourceSpeed;
        float activeSourceDistance;
        uint32_t skippedHp;
        uint32_t skippedLp;
        float temperature;
        float pressure;
    };

    extern ChaseCarData chaseCarData;
};