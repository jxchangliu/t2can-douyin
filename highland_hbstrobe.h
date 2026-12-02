#pragma once
// ══ 前大灯爆闪 v7：拨杆车型 0x249 SCCM_leftStalk ══
// 70 ms 半周期交替 PULL/IDLE，只在拨杆车型的车身 CAN A 上发送。
static constexpr uint8_t HB249_CKSUM_CTR[16] = {
  0x9B, 0xE8, 0x2A, 0xD3, 0xD3, 0x83, 0x4C, 0x5E,
  0x3F, 0x5E, 0xE2, 0x28, 0x3A, 0x13, 0xAF, 0xCE
};
static uint8_t hb249Crc8(const uint8_t *data, uint8_t len) {
  uint8_t crc = 0x00;
  for (uint8_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (uint8_t bit = 0; bit < 8; bit++)
      crc = (crc & 0x80) ? (uint8_t)((crc << 1) ^ 0x2F) : (uint8_t)(crc << 1);
  }
  return crc;
}

static volatile bool hbStrobeEnabled = false;
static volatile bool hbStockValid = false;
static volatile uint8_t hbStockData[4] = {};
static volatile uint8_t hbCounter = 0;
static volatile uint32_t hbLastMs = 0;
static volatile uint8_t hbPhase = 0;
static volatile uint32_t hbTxOk = 0, hbTxFail = 0;
static volatile uint32_t hbStockRx = 0;
static volatile uint32_t hbStockMs = 0;
static portMUX_TYPE hbMux = portMUX_INITIALIZER_UNLOCKED;

struct HbStatsSnapshot {
  bool enabled;
  bool stockValid;
  uint8_t stockData[4];
  uint8_t counter;
  uint8_t phase;
  uint32_t stockRx;
  uint32_t stockMs;
  uint32_t txOk;
  uint32_t txFail;
};

static void hbStatsSnapshot(HbStatsSnapshot &out) {
  portENTER_CRITICAL(&hbMux);
  out.enabled = hbStrobeEnabled;
  out.stockValid = hbStockValid;
  memcpy(out.stockData, (const void *)hbStockData, sizeof(out.stockData));
  out.counter = hbCounter;
  out.phase = hbPhase;
  out.stockRx = hbStockRx;
  out.stockMs = hbStockMs;
  out.txOk = hbTxOk;
  out.txFail = hbTxFail;
  portEXIT_CRITICAL(&hbMux);
}

static void hbLoad() {
  Preferences prefs;
  bool enabled = false;
  if (prefs.begin("hbstrobe", true)) {
    enabled = prefs.getBool("en", false);
    prefs.end();
  }
  portENTER_CRITICAL(&hbMux);
  hbStrobeEnabled = enabled;
  portEXIT_CRITICAL(&hbMux);
}

static bool hbApply(bool enabled) {
  Preferences prefs;
  if (!prefs.begin("hbstrobe", false)) return false;
  const bool saved = prefs.putBool("en", enabled) == sizeof(uint8_t);
  prefs.end();
  if (!saved) return false;
  portENTER_CRITICAL(&hbMux);
  hbStrobeEnabled = enabled;
  if (!enabled) hbPhase = 0;
  portEXIT_CRITICAL(&hbMux);
  return true;
}

static void hbObserve249(const uint8_t *data, uint8_t dlc) {
  if (!data || dlc < 4u) return;
  portENTER_CRITICAL(&hbMux);
  memcpy((void *)hbStockData, data, 4u);
  hbCounter = (uint8_t)(data[1] & 0x0Fu);
  hbStockValid = true;
  hbStockRx++;
  hbStockMs = (uint32_t)millis();
  portEXIT_CRITICAL(&hbMux);
}

static bool hbStalkModelActive() {
  // 拨杆车型: 3 老款(5) / Y 老款(3)，BODY+CHASSIS 且 turn=STALK
  return (activeVehicleProfile == 5u || activeVehicleProfile == 3u) &&
         activeVehicleTopology == 2u && activeTurnSignalVariant == TURN_SIGNAL_STALK;
}

static bool hbSend249(const uint8_t stock[4], uint8_t counter, uint8_t beam) {
  if (!mcpReady) return false;
  uint8_t out[4] = {};
  memcpy(out, stock, 4u);
  out[1] = (uint8_t)((out[1] & 0xCFu) | ((beam & 0x03u) << 4));
  out[1] = (uint8_t)((out[1] & 0xF0u) | (counter & 0x0Fu));
  out[2] = (uint8_t)((out[2] & 0xF0u) | (stock[2] & 0x0Fu));
  const uint8_t crcIn[4] = {(uint8_t)(out[1] & 0xF0u), out[2], out[3], 0x00};
  out[0] = (uint8_t)(hb249Crc8(crcIn, 4) ^ HB249_CKSUM_CTR[counter & 0x0Fu]);
  struct can_frame frame = {};
  frame.can_id = 0x249u;
  frame.can_dlc = 4u;
  memcpy(frame.data, out, 4u);
  const uint32_t txEpoch = canTxEpochSnapshot();
  MCP2515::ERROR err = MCP2515::ERROR_FAIL;
  return canTxMcpSendValidated(&frame, txEpoch,
      [](struct can_frame *, void *) -> bool {
        HbStatsSnapshot current;
        hbStatsSnapshot(current);
        return current.enabled && hbStalkModelActive() && current.stockValid &&
            (uint32_t)((uint32_t)millis() - current.stockMs) <= 500u;
      }, nullptr, err) && err == MCP2515::ERROR_OK;
}

static void hbTick() {
  HbStatsSnapshot state;
  hbStatsSnapshot(state);
  if (!state.enabled || !state.stockValid || !hbStalkModelActive() ||
      (uint32_t)((uint32_t)millis() - state.stockMs) > 500u) return;
  const uint32_t now = (uint32_t)millis();
  if ((uint32_t)(now - hbLastMs) < 70u) return;
  if (canTxAdministrativeHold) return;

  const uint8_t nextCounter = (uint8_t)((state.counter + 1u) & 0x0Fu);
  const uint8_t beam = state.phase == 0u ? 1u : 0u;
  portENTER_CRITICAL(&hbMux);
  hbLastMs = now;
  hbCounter = nextCounter;
  hbPhase ^= 1u;
  portEXIT_CRITICAL(&hbMux);
  const bool ok = hbSend249(state.stockData, nextCounter, beam);
  portENTER_CRITICAL(&hbMux);
  if (ok) hbTxOk++;
  else hbTxFail++;
  portEXIT_CRITICAL(&hbMux);
}
