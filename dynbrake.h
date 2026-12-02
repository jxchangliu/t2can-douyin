#pragma once
// Existing 0x3E9 request, restricted to BODY + CHASSIS. Vehicle effect remains experimental.
static bool dynBrakeEnabled = false;
static uint8_t dynBrakeMode = 1;
static bool dynBrakeLit = false;
static uint8_t dynBrakeStockData[8] = {};
static bool dynBrakeStockValid = false;
static uint32_t dynBrakeStockMs = 0, dynBrakeLastTxMs = 0;
static uint8_t dynBrakeCounter = 0;
static uint32_t dynBrakeTxOk = 0, dynBrakeTxFail = 0;
static portMUX_TYPE dynBrakeMux = portMUX_INITIALIZER_UNLOCKED;
struct DynBrakeStatsSnapshot {
  bool enabled, lit, stockValid;
  uint8_t mode;
  uint32_t txOk, txFail;
};
static bool dynBrakeSupported() {
  return activeVehicleTopology == VEHICLE_TOPOLOGY_STANDARD_BODY_CHASSIS &&
      !activeProfileUsesYlTopology();
}
static void dynBrakeSnapshot(DynBrakeStatsSnapshot &out) {
  portENTER_CRITICAL(&dynBrakeMux);
  out = {dynBrakeEnabled, dynBrakeLit, dynBrakeStockValid, dynBrakeMode, dynBrakeTxOk, dynBrakeTxFail};
  portEXIT_CRITICAL(&dynBrakeMux);
}
static void dynBrakeLoad() {
  Preferences prefs;
  if (prefs.begin("dynbrake", true)) {
    uint8_t config[2] = {};
    if (prefs.getBytesLength("cfg") == sizeof(config) &&
        prefs.getBytes("cfg", config, sizeof(config)) == sizeof(config)) {
      dynBrakeEnabled = config[0] != 0;
      dynBrakeMode = config[1] == 2u ? 2u : 1u;
    } else {
      dynBrakeEnabled = prefs.getBool("en", false);
      dynBrakeMode = prefs.getUChar("mode", 1) == 2u ? 2u : 1u;
    }
    prefs.end();
  }
  // The old deep-press decoder read a byte without a corresponding DBC signal.
  if (dynBrakeMode == 2u) dynBrakeEnabled = false;
}
static bool dynBrakeApply(bool enabled, uint8_t mode) {
  const uint8_t config[2] = {(uint8_t)(enabled ? 1u : 0u), (uint8_t)(mode == 2u ? 2u : 1u)};
  Preferences prefs;
  if (!prefs.begin("dynbrake", false)) return false;
  const bool saved = prefs.putBytes("cfg", config, sizeof(config)) == sizeof(config);
  prefs.end();
  if (!saved) return false;
  portENTER_CRITICAL(&dynBrakeMux);
  dynBrakeEnabled = enabled;
  dynBrakeMode = config[1];
  portEXIT_CRITICAL(&dynBrakeMux);
  return true;
}
static void dynBrakeStockObserve(const uint8_t *data, uint8_t dlc) {
  if (!data || dlc != 8u || teslaAdditiveChecksumPure(0x3E9u, data) != data[7]) return;
  portENTER_CRITICAL(&dynBrakeMux);
  memcpy(dynBrakeStockData, data, 8u);
  dynBrakeStockMs = (uint32_t)millis();
  dynBrakeCounter = (uint8_t)(data[6] >> 4);
  dynBrakeStockValid = true;
  portEXIT_CRITICAL(&dynBrakeMux);
}
static bool dynBrakeValidateTx(struct can_frame *frame, void *context) {
  const bool lit = *(const bool *)context;
  bool allowed;
  portENTER_CRITICAL(&dynBrakeMux);
  allowed = dynBrakeSupported() && dynBrakeStockValid &&
      (uint32_t)((uint32_t)millis() - dynBrakeStockMs) <= 500u &&
      (!lit || dynBrakeEnabled);
  if (allowed) {
    memcpy(frame->data, dynBrakeStockData, 8u);
    if (lit) frame->data[2] |= 0x40u;
    else frame->data[2] &= (uint8_t)~0x40u;
    dynBrakeCounter = (uint8_t)((dynBrakeCounter + 1u) & 0x0Fu);
    frame->data[6] = (uint8_t)((frame->data[6] & 0x0Fu) | (dynBrakeCounter << 4));
    frame->data[7] = teslaAdditiveChecksumPure(0x3E9u, frame->data);
  }
  portEXIT_CRITICAL(&dynBrakeMux);
  return allowed;
}
static void dynBrakeSend(bool lit) {
  struct can_frame frame = {};
  frame.can_id = 0x3E9u;
  frame.can_dlc = 8u;
  MCP2515::ERROR err = MCP2515::ERROR_FAIL;
  const bool ok = canTxMcpSendValidated(&frame, canTxEpochSnapshot(),
      dynBrakeValidateTx, &lit, err) && err == MCP2515::ERROR_OK;
  portENTER_CRITICAL(&dynBrakeMux);
  if (ok) { dynBrakeTxOk++; dynBrakeLit = lit; }
  else dynBrakeTxFail++;
  dynBrakeLastTxMs = (uint32_t)millis();
  portEXIT_CRITICAL(&dynBrakeMux);
}
static void dynBrakeService145(const uint8_t *data, uint8_t dlc) {
  if (!data || dlc < 6u || !dynBrakeSupported()) return;
  DynBrakeStatsSnapshot state;
  dynBrakeSnapshot(state);
  // Model3CAN.dbc: ESP_driverBrakeApply = 29|2, only enum 2 means applied.
  // Enum 3 is Faulty_SNA and must never be treated as a press.
  const bool pressed = ((data[3] >> 5) & 3u) == 2u;
  const bool wantLit = state.enabled && pressed && state.mode == 1u;
  if (wantLit != state.lit ||
      (wantLit && (uint32_t)((uint32_t)millis() - dynBrakeLastTxMs) >= 500u))
    dynBrakeSend(wantLit);
}
