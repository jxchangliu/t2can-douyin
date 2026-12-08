#pragma once

// One feature source tree produces two hardware images. Release builds pass
// T2CAN_BOARD_PROFILE explicitly. The default preserves the original
// integrated Waveshare target for Arduino IDE users.
#define T2CAN_BOARD_WAVESHARE_CAN2CH 1
#define T2CAN_BOARD_N16R8_MODULAR    2

#ifndef T2CAN_BOARD_PROFILE
#define T2CAN_BOARD_PROFILE T2CAN_BOARD_WAVESHARE_CAN2CH
#endif

#if T2CAN_BOARD_PROFILE == T2CAN_BOARD_WAVESHARE_CAN2CH

#define T2CAN_BOARD_ID                 "waveshare-can2ch"
#define T2CAN_BOARD_NAME               "Waveshare ESP32-S3-CAN-2CH"
#define T2CAN_CAN_A_CONTROLLER_NAME    "XL2515"
#define T2CAN_MCP_CLOCK_MHZ            16
#define T2CAN_MCP_SPI_HZ               10000000UL

#define CAN_TX                         15
#define CAN_RX                         16
#define MCP2515_SCLK                   21
#define MCP2515_MOSI                   41
#define MCP2515_MISO                   42
#define MCP2515_CS                     17
#define MCP2515_INT                    18
#define MCP2515_RST                    (-1)

#elif T2CAN_BOARD_PROFILE == T2CAN_BOARD_N16R8_MODULAR

#define T2CAN_BOARD_ID                 "n16r8-modular"
#define T2CAN_BOARD_NAME               "ESP32-S3 N16R8-M DIY Dual CAN"
#define T2CAN_CAN_A_CONTROLLER_NAME    "MCP2515"
#define T2CAN_MCP_CLOCK_MHZ            8
// R3-diy1 is the validated split-board hardware baseline. Do not substitute
// the integrated Waveshare CAN pins or the later R9/R11 experimental mapping.
#define T2CAN_MCP_SPI_HZ               10000000UL

// CAN B: ESP32-S3 TWAI -> dedicated SN65HVD230.
#define CAN_TX                         7
#define CAN_RX                         6
// CAN A: external 8 MHz MCP2515 module, matching R3-diy1 wiring.
#define MCP2515_SCLK                   12
#define MCP2515_MOSI                   11
#define MCP2515_MISO                   13
#define MCP2515_CS                     10
#define MCP2515_INT                    (-1)
#define MCP2515_RST                    9

#else
#error "Unsupported T2CAN_BOARD_PROFILE"
#endif
