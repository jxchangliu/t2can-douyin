#pragma once
// ══ GPIO 输出控制（扩展排针 P1: GPIO3-14）══
#if T2CAN_BOARD_PROFILE == T2CAN_BOARD_N16R8_MODULAR
// R3-diy1 reserves GPIO6/7 for TWAI and GPIO9-13 for MCP2515.
static constexpr uint8_t GPIO_CTRL_PIN_LIST[] = {3, 4, 5, 8, 14};
#else
static constexpr uint8_t GPIO_CTRL_PIN_LIST[] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14};
#endif
static constexpr uint8_t GPIO_CTRL_COUNT = sizeof(GPIO_CTRL_PIN_LIST) / sizeof(GPIO_CTRL_PIN_LIST[0]);

static constexpr bool gpioCtrlPinsAreFree() {
  for (const uint8_t pin : GPIO_CTRL_PIN_LIST)
    if (pin == CAN_TX || pin == CAN_RX || pin == MCP2515_CS || pin == MCP2515_INT ||
        pin == MCP2515_SCLK || pin == MCP2515_MOSI || pin == MCP2515_MISO ||
        pin == MCP2515_RST) return false;
  return true;
}
static_assert(gpioCtrlPinsAreFree(), "GPIO controls overlap CAN pins");

static bool gpioCtrlStates[GPIO_CTRL_COUNT] = {};
static uint8_t gpioCtrlIndexFor(uint8_t pin) {
  for (uint8_t i = 0; i < GPIO_CTRL_COUNT; i++)
    if (GPIO_CTRL_PIN_LIST[i] == pin) return i;
  return 0xFFu;
}
static void gpioCtrlInit() {
  Preferences prefs;
  const bool opened = prefs.begin("gpioctl", true);
  for (uint8_t i = 0; i < GPIO_CTRL_COUNT; i++) {
    char key[8];
    snprintf(key, sizeof(key), "p%u", GPIO_CTRL_PIN_LIST[i]);
    gpioCtrlStates[i] = opened && prefs.getBool(key, false);
    pinMode(GPIO_CTRL_PIN_LIST[i], OUTPUT);
    digitalWrite(GPIO_CTRL_PIN_LIST[i], gpioCtrlStates[i] ? HIGH : LOW);
  }
  if (opened) prefs.end();
}
static bool gpioCtrlSet(uint8_t pin, bool on) {
  const uint8_t idx = gpioCtrlIndexFor(pin);
  if (idx == 0xFFu) return false;
  Preferences prefs;
  if (!prefs.begin("gpioctl", false)) return false;
  char key[8];
  snprintf(key, sizeof(key), "p%u", pin);
  if (prefs.putBool(key, on) != sizeof(uint8_t)) { prefs.end(); return false; }
  prefs.end();
  digitalWrite(pin, on ? HIGH : LOW);
  gpioCtrlStates[idx] = on;
  return true;
}
