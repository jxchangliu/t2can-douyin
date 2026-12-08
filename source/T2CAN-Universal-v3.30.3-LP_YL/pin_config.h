/*
 * @Description: Compile-time T2CAN hardware profile pin map
 * @Author: LILYGO_L / Waveshare ESP32-S3-CAN-2CH
 * @Date: 2023-06-05 13:01:59
 * @LastEditTime: 2026-11-27
 */
#pragma once

// Integrated Waveshare and modular N16R8 boards share feature logic but not
// SPI wiring or oscillator frequency. Keep that distinction in one layer.
#include "board_profile.h"
