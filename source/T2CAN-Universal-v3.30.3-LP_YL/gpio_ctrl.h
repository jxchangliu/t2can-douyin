#pragma once
// ══ GPIO 输出控制（扩展排针 P1: GPIO3-14）══
static constexpr uint8_t GPIO_CTRL_PIN_LIST[] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14};
static constexpr uint8_t GPIO_CTRL_COUNT = 12;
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
