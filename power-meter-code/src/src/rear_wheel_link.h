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
// #define CHASE_CAR_UNIT_MAC // {0x1c, 0xdb, 0xd4, 0xa7, 0x10, 0x9c} CHASE CAR UNIT
#define CHASE_CAR_UNIT_MAC {0x1c, 0xdb, 0xd4, 0xa7, 0x08, 0xa4} // Rear wheel
#define CHASE_CAR_UNIT_CHANNEL 1
#define CHASE_CAR_UPDATE_RATE 200 // Update interval in ms.

// TODO: Shared library / class with the chase car unit.

namespace RearWheelLink
{
    void begin();

    inline void m_send();
    inline void m_getData();
    void m_run(void *pvParameters);
    // void m_onReceive(const esp_now_recv_info_t *receivedInfo, const uint8_t *incomingData, int len); // New API
    void m_onReceive(const uint8_t *mac_addr, const uint8_t *data, int data_len); // Old API.
    struct __attribute__((__packed__)) LinkData
    {
        int pattern;
        float position;
        float velocity;
    };
    
    void extrapolateData(LinkData &data);
    extern LinkData linkData;
};