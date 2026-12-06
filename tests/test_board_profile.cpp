#include <cassert>
#include <cstring>

#include "../source/T2CAN-Universal-v3.30.3-LP_YL/pin_config.h"

int main() {
#if T2CAN_BOARD_PROFILE == T2CAN_BOARD_N16R8_MODULAR
  static_assert(CAN_TX == 7 && CAN_RX == 6, "N16R8 TWAI mapping mismatch");
  static_assert(MCP2515_CS == 10, "N16R8 CS mismatch");
  static_assert(MCP2515_SCLK == 12, "N16R8 SCK mismatch");
  static_assert(MCP2515_MOSI == 11, "N16R8 MOSI mismatch");
  static_assert(MCP2515_MISO == 13, "N16R8 MISO mismatch");
  static_assert(MCP2515_RST == 9, "N16R8 reset mismatch");
  static_assert(MCP2515_INT == -1, "N16R8 interrupt must be unused");
  static_assert(T2CAN_MCP_CLOCK_MHZ == 8, "N16R8 clock mismatch");
  static_assert(T2CAN_MCP_SPI_HZ == 10000000UL, "N16R8 SPI mismatch");
  assert(std::strcmp(T2CAN_BOARD_ID, "n16r8-modular") == 0);
#elif T2CAN_BOARD_PROFILE == T2CAN_BOARD_WAVESHARE_CAN2CH
  static_assert(CAN_TX == 15 && CAN_RX == 16, "Waveshare TWAI mapping mismatch");
  static_assert(MCP2515_CS == 17, "Waveshare CS mismatch");
  static_assert(MCP2515_SCLK == 21, "Waveshare SCK mismatch");
  static_assert(MCP2515_MOSI == 41, "Waveshare MOSI mismatch");
  static_assert(MCP2515_MISO == 42, "Waveshare MISO mismatch");
  static_assert(MCP2515_RST == -1, "Waveshare reset mismatch");
  static_assert(MCP2515_INT == 18, "Waveshare interrupt mismatch");
  static_assert(T2CAN_MCP_CLOCK_MHZ == 16, "Waveshare clock mismatch");
  static_assert(T2CAN_MCP_SPI_HZ == 10000000UL, "Waveshare SPI mismatch");
  assert(std::strcmp(T2CAN_BOARD_ID, "waveshare-can2ch") == 0);
#else
#error "Test must use a supported board profile"
#endif
  return 0;
}
