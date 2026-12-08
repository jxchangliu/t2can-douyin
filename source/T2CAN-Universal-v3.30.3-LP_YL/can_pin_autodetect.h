#pragma once

#include <esp_twai.h>
#include <esp_twai_onchip.h>
#include <driver/pulse_cnt.h>
#include <nvs.h>

#include "can_pin_autodetect_pure.h"

static volatile int8_t canTwaiRuntimeTxPin = CAN_TX;
static volatile int8_t canTwaiRuntimeRxPin = CAN_RX;
static volatile uint8_t canPinSavedDirection = CAN_PIN_DIRECTION_UNKNOWN_PURE;
static volatile uint8_t canPinPreferredDirection = CAN_PIN_DIRECTION_NORMAL_PURE;
static volatile uint8_t canPinConfirmedDirection = CAN_PIN_DIRECTION_UNKNOWN_PURE;
static volatile uint8_t canPinDetectPhase = CAN_PIN_PHASE_FIXED_PURE;
static volatile bool canPinDetectionActive = false;
static volatile bool canPinDetectionMaintenanceParked = false;
static volatile bool canPinNvsHealthy = true;
static volatile bool canPinDirectionPersisted = false;
static volatile uint32_t canPinPreferredTotalFrames = 0u;
static volatile uint32_t canPinPreferredBurstFrames = 0u;
static volatile uint8_t canPinPreferredDistinctIds = 0u;
static volatile uint32_t canPinAlternateBurstFrames = 0u;
static volatile uint8_t canPinAlternateDistinctIds = 0u;
static volatile uint32_t canPinAlternateActivityMs = 0u;
static volatile uint32_t canPinAlternateEdgesLastWindow = 0u;
static volatile uint32_t canPinProbeErrorEvents = 0u;
static volatile uint8_t canPinLastError = 0u;

enum CanPinRuntimeError : uint8_t {
  CAN_PIN_ERROR_NONE = 0u,
  CAN_PIN_ERROR_NVS_READ = 1u,
  CAN_PIN_ERROR_NVS_WRITE = 2u,
  CAN_PIN_ERROR_PROBE_CREATE = 3u,
  CAN_PIN_ERROR_PROBE_FILTER = 4u,
  CAN_PIN_ERROR_PROBE_CALLBACK = 5u,
  CAN_PIN_ERROR_PROBE_ENABLE = 6u,
  CAN_PIN_ERROR_PROBE_STOP = 7u,
  CAN_PIN_ERROR_ACTIVITY_COUNTER = 8u,
};

static inline int8_t canTwaiActiveTxPin() {
  return __atomic_load_n(&canTwaiRuntimeTxPin, __ATOMIC_ACQUIRE);
}

static inline int8_t canTwaiActiveRxPin() {
  return __atomic_load_n(&canTwaiRuntimeRxPin, __ATOMIC_ACQUIRE);
}

static const char *canPinDirectionName(uint8_t direction) {
  switch (direction) {
    case CAN_PIN_DIRECTION_NORMAL_PURE: return "TX7_RX6";
    case CAN_PIN_DIRECTION_SWAPPED_PURE: return "TX6_RX7";
    default: return "UNKNOWN";
  }
}

static const char *canPinDetectPhaseName(uint8_t phase) {
  switch (phase) {
    case CAN_PIN_PHASE_FIXED_PURE: return "FIXED";
    case CAN_PIN_PHASE_VERIFY_PREFERRED_PURE: return "VERIFY_PREFERRED";
    case CAN_PIN_PHASE_QUALIFY_ALTERNATE_PURE: return "QUALIFY_ALTERNATE";
    case CAN_PIN_PHASE_VERIFY_ALTERNATE_PURE: return "VERIFY_ALTERNATE";
    case CAN_PIN_PHASE_CONFIRMED_PURE: return "CONFIRMED";
    case CAN_PIN_PHASE_WAITING_SILENT_PURE: return "WAITING_SILENT";
    case CAN_PIN_PHASE_MAINTENANCE_PURE: return "MAINTENANCE";
    case CAN_PIN_PHASE_ERROR_PURE: return "ERROR";
    default: return "UNKNOWN";
  }
}

static const char *canPinErrorName(uint8_t error) {
  switch (error) {
    case CAN_PIN_ERROR_NONE: return "NONE";
    case CAN_PIN_ERROR_NVS_READ: return "NVS_READ";
    case CAN_PIN_ERROR_NVS_WRITE: return "NVS_WRITE";
    case CAN_PIN_ERROR_PROBE_CREATE: return "PROBE_CREATE";
    case CAN_PIN_ERROR_PROBE_FILTER: return "PROBE_FILTER";
    case CAN_PIN_ERROR_PROBE_CALLBACK: return "PROBE_CALLBACK";
    case CAN_PIN_ERROR_PROBE_ENABLE: return "PROBE_ENABLE";
    case CAN_PIN_ERROR_PROBE_STOP: return "PROBE_STOP";
    case CAN_PIN_ERROR_ACTIVITY_COUNTER: return "ACTIVITY_COUNTER";
    default: return "UNKNOWN";
  }
}

static void canPinPutBothInputs() {
#if T2CAN_BOARD_PROFILE == T2CAN_BOARD_N16R8_MODULAR
  pinMode(6, INPUT_PULLUP);
  pinMode(7, INPUT_PULLUP);
#else
  pinMode(CAN_TX, INPUT_PULLUP);
  pinMode(CAN_RX, INPUT_PULLUP);
#endif
}

#if T2CAN_BOARD_PROFILE == T2CAN_BOARD_N16R8_MODULAR

static constexpr const char *CAN_PIN_NVS_NAMESPACE = "canpins";
static constexpr const char *CAN_PIN_NVS_RECORD_KEY = "route";

struct CanPinProbeStatsRuntime {
  volatile uint32_t totalValidFrames;
  volatile uint32_t burstValidFrames;
  volatile uint32_t errorEvents;
  volatile TickType_t lastValidTick;
  volatile uint8_t distinctCount;
  volatile uint16_t distinctIds[4];
};

struct CanPinProbeSnapshotRuntime {
  uint32_t totalValidFrames;
  uint32_t burstValidFrames;
  uint32_t errorEvents;
  uint8_t distinctCount;
};

static CanPinProbeStatsRuntime canPinProbeStats = {};
static twai_node_handle_t canPinProbeNode = nullptr;
static bool canPinProbeEnabled = false;
static pcnt_unit_handle_t canPinActivityUnit = nullptr;
static pcnt_channel_handle_t canPinActivityChannel = nullptr;
static bool canPinActivityEnabled = false;

static void canPinProbeStatsReset() {
  canPinProbeStats.totalValidFrames = 0u;
  canPinProbeStats.burstValidFrames = 0u;
  canPinProbeStats.errorEvents = 0u;
  canPinProbeStats.lastValidTick = 0u;
  canPinProbeStats.distinctCount = 0u;
  for (uint8_t i = 0; i < 4u; i++) canPinProbeStats.distinctIds[i] = 0u;
}

static CanPinProbeSnapshotRuntime canPinProbeSnapshot() {
  CanPinProbeSnapshotRuntime out = {};
  out.totalValidFrames = __atomic_load_n(
      &canPinProbeStats.totalValidFrames, __ATOMIC_ACQUIRE);
  out.burstValidFrames = __atomic_load_n(
      &canPinProbeStats.burstValidFrames, __ATOMIC_ACQUIRE);
  out.errorEvents = __atomic_load_n(
      &canPinProbeStats.errorEvents, __ATOMIC_ACQUIRE);
  out.distinctCount = __atomic_load_n(
      &canPinProbeStats.distinctCount, __ATOMIC_ACQUIRE);
  return out;
}

static bool IRAM_ATTR canPinProbeRxCallback(
    twai_node_handle_t handle, const twai_rx_done_event_data_t *, void *userCtx) {
  auto *stats = static_cast<CanPinProbeStatsRuntime *>(userCtx);
  uint8_t data[8] = {};
  twai_frame_t frame = {};
  frame.buffer = data;
  frame.buffer_len = sizeof(data);
  if (twai_node_receive_from_isr(handle, &frame) != ESP_OK) return false;
  if (frame.header.ide || frame.header.rtr || frame.header.fdf ||
      frame.header.dlc > 8u || frame.header.id > 0x7FFu) return false;

  const TickType_t now = xTaskGetTickCountFromISR();
  const TickType_t last = stats->lastValidTick;
  if (last == 0u ||
      (TickType_t)(now - last) > pdMS_TO_TICKS(CAN_PIN_VALID_BURST_GAP_MS_PURE)) {
    stats->burstValidFrames = 0u;
    stats->distinctCount = 0u;
    for (uint8_t i = 0; i < 4u; i++) stats->distinctIds[i] = 0u;
  }
  stats->lastValidTick = now;
  __atomic_add_fetch(&stats->totalValidFrames, 1u, __ATOMIC_RELAXED);
  __atomic_add_fetch(&stats->burstValidFrames, 1u, __ATOMIC_RELAXED);

  uint8_t distinct = stats->distinctCount;
  bool seen = false;
  for (uint8_t i = 0; i < distinct && i < 4u; i++) {
    if (stats->distinctIds[i] == (uint16_t)frame.header.id) {
      seen = true;
      break;
    }
  }
  if (!seen && distinct < 4u) {
    stats->distinctIds[distinct] = (uint16_t)frame.header.id;
    __atomic_store_n(&stats->distinctCount, (uint8_t)(distinct + 1u),
                     __ATOMIC_RELEASE);
  }
  return false;
}

static bool IRAM_ATTR canPinProbeErrorCallback(
    twai_node_handle_t, const twai_error_event_data_t *, void *userCtx) {
  auto *stats = static_cast<CanPinProbeStatsRuntime *>(userCtx);
  __atomic_add_fetch(&stats->errorEvents, 1u, __ATOMIC_RELAXED);
  return false;
}

static bool canPinProbeStop() {
  bool ok = true;
  if (canPinProbeNode) {
    if (canPinProbeEnabled) {
      const esp_err_t disable = twai_node_disable(canPinProbeNode);
      if (disable != ESP_OK) ok = false;
    }
    if (ok && twai_node_delete(canPinProbeNode) != ESP_OK) ok = false;
  }
  canPinProbeNode = nullptr;
  canPinProbeEnabled = false;
  canPinPutBothInputs();
  if (!ok) canPinLastError = CAN_PIN_ERROR_PROBE_STOP;
  return ok;
}

static bool canPinProbeStart(int8_t rxPin) {
  if (!canPinProbeStop()) return false;
  canPinProbeStatsReset();
  canPinPutBothInputs();

  twai_onchip_node_config_t config = {};
  config.io_cfg.tx = (gpio_num_t)-1;
  config.io_cfg.rx = (gpio_num_t)rxPin;
  config.io_cfg.quanta_clk_out = (gpio_num_t)-1;
  config.io_cfg.bus_off_indicator = (gpio_num_t)-1;
  config.bit_timing.bitrate = 500000u;
  config.timestamp_resolution_hz = 1000000u;
  config.flags.enable_listen_only = true;

  esp_err_t err = twai_new_node_onchip(&config, &canPinProbeNode);
  if (err != ESP_OK) {
    canPinProbeNode = nullptr;
    canPinLastError = CAN_PIN_ERROR_PROBE_CREATE;
    return false;
  }

  twai_mask_filter_config_t filter = {};
  filter.id = 0u;
  filter.mask = 0u;
  filter.is_ext = false;
  filter.no_fd = true;
  err = twai_node_config_mask_filter(canPinProbeNode, 0u, &filter);
  if (err != ESP_OK) {
    canPinLastError = CAN_PIN_ERROR_PROBE_FILTER;
    (void)canPinProbeStop();
    return false;
  }

  twai_event_callbacks_t callbacks = {};
  callbacks.on_rx_done = canPinProbeRxCallback;
  callbacks.on_error = canPinProbeErrorCallback;
  err = twai_node_register_event_callbacks(
      canPinProbeNode, &callbacks, &canPinProbeStats);
  if (err != ESP_OK) {
    canPinLastError = CAN_PIN_ERROR_PROBE_CALLBACK;
    (void)canPinProbeStop();
    return false;
  }

  err = twai_node_enable(canPinProbeNode);
  if (err != ESP_OK) {
    canPinLastError = CAN_PIN_ERROR_PROBE_ENABLE;
    (void)canPinProbeStop();
    return false;
  }
  canPinProbeEnabled = true;
  return true;
}

static bool canPinActivityStop() {
  bool ok = true;
  if (canPinActivityUnit && canPinActivityEnabled) {
    if (pcnt_unit_stop(canPinActivityUnit) != ESP_OK) ok = false;
    if (pcnt_unit_disable(canPinActivityUnit) != ESP_OK) ok = false;
  }
  canPinActivityEnabled = false;
  if (canPinActivityChannel) {
    if (pcnt_del_channel(canPinActivityChannel) != ESP_OK) ok = false;
    canPinActivityChannel = nullptr;
  }
  if (canPinActivityUnit) {
    if (pcnt_del_unit(canPinActivityUnit) != ESP_OK) ok = false;
    canPinActivityUnit = nullptr;
  }
  if (!ok) canPinLastError = CAN_PIN_ERROR_ACTIVITY_COUNTER;
  return ok;
}

static bool canPinActivityStart(int8_t pin) {
  if (!canPinActivityStop()) return false;
  canPinPutBothInputs();

  pcnt_unit_config_t unitConfig = {};
  pcnt_chan_config_t channelConfig = {};
  unitConfig.low_limit = -1;
  unitConfig.high_limit = 30000;
  if (pcnt_new_unit(&unitConfig, &canPinActivityUnit) != ESP_OK) goto fail;

  channelConfig.edge_gpio_num = pin;
  channelConfig.level_gpio_num = -1;
  if (pcnt_new_channel(canPinActivityUnit, &channelConfig,
                       &canPinActivityChannel) != ESP_OK) goto fail;
  if (pcnt_channel_set_edge_action(
          canPinActivityChannel, PCNT_CHANNEL_EDGE_ACTION_INCREASE,
          PCNT_CHANNEL_EDGE_ACTION_HOLD) != ESP_OK) goto fail;
  if (pcnt_channel_set_level_action(
          canPinActivityChannel, PCNT_CHANNEL_LEVEL_ACTION_KEEP,
          PCNT_CHANNEL_LEVEL_ACTION_KEEP) != ESP_OK) goto fail;
  if (pcnt_unit_enable(canPinActivityUnit) != ESP_OK) goto fail;
  canPinActivityEnabled = true;
  if (pcnt_unit_clear_count(canPinActivityUnit) != ESP_OK) goto fail;
  if (pcnt_unit_start(canPinActivityUnit) != ESP_OK) goto fail;
  return true;

fail:
  canPinLastError = CAN_PIN_ERROR_ACTIVITY_COUNTER;
  (void)canPinActivityStop();
  return false;
}

static bool canPinActivityReadAndClear(uint32_t &edges) {
  edges = 0u;
  if (!canPinActivityEnabled || !canPinActivityUnit) return false;
  int count = 0;
  if (pcnt_unit_get_count(canPinActivityUnit, &count) != ESP_OK ||
      pcnt_unit_clear_count(canPinActivityUnit) != ESP_OK) {
    canPinLastError = CAN_PIN_ERROR_ACTIVITY_COUNTER;
    return false;
  }
  edges = count > 0 ? (uint32_t)count : 0u;
  return true;
}

static bool canPinLoadDirection(uint8_t &direction) {
  direction = CAN_PIN_DIRECTION_UNKNOWN_PURE;
  nvs_handle_t handle = 0;
  esp_err_t err = nvs_open(CAN_PIN_NVS_NAMESPACE, NVS_READONLY, &handle);
  if (err == ESP_ERR_NVS_NOT_FOUND) return true;
  if (err != ESP_OK) {
    canPinNvsHealthy = false;
    canPinLastError = CAN_PIN_ERROR_NVS_READ;
    return false;
  }
  uint32_t record = 0u;
  err = nvs_get_u32(handle, CAN_PIN_NVS_RECORD_KEY, &record);
  nvs_close(handle);
  if (err == ESP_ERR_NVS_NOT_FOUND) return true;
  if (err != ESP_OK) {
    canPinNvsHealthy = false;
    canPinLastError = CAN_PIN_ERROR_NVS_READ;
    return false;
  }
  direction = canPinDecodeRecordPure(record);
  return true;
}

static bool canPinSaveDirection(uint8_t direction) {
  if (!canPinDirectionValidPure(direction)) return false;
  if (canPinDirectionPersisted && canPinSavedDirection == direction) return true;
  nvs_handle_t handle = 0;
  esp_err_t err = nvs_open(CAN_PIN_NVS_NAMESPACE, NVS_READWRITE, &handle);
  if (err == ESP_OK) {
    err = nvs_set_u32(handle, CAN_PIN_NVS_RECORD_KEY,
                      canPinEncodeRecordPure(direction));
  }
  if (err == ESP_OK) err = nvs_commit(handle);
  if (handle) nvs_close(handle);
  if (err != ESP_OK) {
    canPinNvsHealthy = false;
    canPinLastError = CAN_PIN_ERROR_NVS_WRITE;
    return false;
  }
  canPinSavedDirection = direction;
  canPinDirectionPersisted = true;
  return true;
}

static void canPinPublishProbe(
    const CanPinProbeSnapshotRuntime &snapshot, bool alternate) {
  canPinProbeErrorEvents = snapshot.errorEvents;
  if (alternate) {
    canPinAlternateBurstFrames = snapshot.burstValidFrames;
    canPinAlternateDistinctIds = snapshot.distinctCount;
  } else {
    canPinPreferredTotalFrames = snapshot.totalValidFrames;
    canPinPreferredBurstFrames = snapshot.burstValidFrames;
    canPinPreferredDistinctIds = snapshot.distinctCount;
  }
}

static bool canPinMaintenanceCheckAndPark();

static bool canPinConfirmDirection(uint8_t direction) {
  if (!canPinDirectionValidPure(direction)) return false;
  if (canMaintenanceActive()) {
    (void)canPinMaintenanceCheckAndPark();
    return false;
  }
  if (!canPinProbeStop() || !canPinActivityStop()) return false;
  __atomic_store_n(&canTwaiRuntimeTxPin,
                   canPinTxForDirectionPure(direction), __ATOMIC_RELEASE);
  __atomic_store_n(&canTwaiRuntimeRxPin,
                   canPinRxForDirectionPure(direction), __ATOMIC_RELEASE);
  canPinConfirmedDirection = direction;
  (void)canPinSaveDirection(direction);
  canPinDetectPhase = CAN_PIN_PHASE_CONFIRMED_PURE;
  canPinAlternateActivityMs = 0u;
  if (canMaintenanceActive()) {
    canPinDetectPhase = CAN_PIN_PHASE_MAINTENANCE_PURE;
    __atomic_store_n(&canPinDetectionMaintenanceParked, true,
                     __ATOMIC_RELEASE);
    __atomic_store_n(&canPinDetectionActive, false, __ATOMIC_RELEASE);
    return false;
  }
  canPinDetectionActive = false;
  canPinPutBothInputs();
  T2CAN_SERIAL_PRINTF(
      "[CAN B PIN] confirmed %s TX=%d RX=%d persisted=%s\n",
      canPinDirectionName(direction), canTwaiActiveTxPin(),
      canTwaiActiveRxPin(), canPinDirectionPersisted ? "YES" : "NO");
  return true;
}

static bool canPinMaintenanceCheckAndPark() {
  if (!canMaintenanceActive()) return false;
  (void)canPinProbeStop();
  (void)canPinActivityStop();
  canPinDetectPhase = CAN_PIN_PHASE_MAINTENANCE_PURE;
  __atomic_store_n(&canPinDetectionMaintenanceParked, true, __ATOMIC_RELEASE);
  __atomic_store_n(&canPinDetectionActive, false, __ATOMIC_RELEASE);
  return true;
}

static bool canPinStartPreferredProbe(uint8_t preferred) {
  canPinDetectPhase = CAN_PIN_PHASE_VERIFY_PREFERRED_PURE;
  canPinAlternateActivityMs = 0u;
  canPinAlternateEdgesLastWindow = 0u;
  canPinPreferredTotalFrames = 0u;
  canPinPreferredBurstFrames = 0u;
  canPinPreferredDistinctIds = 0u;
  canPinAlternateBurstFrames = 0u;
  canPinAlternateDistinctIds = 0u;
  if (!canPinProbeStart(canPinRxForDirectionPure(preferred))) return false;
  // Failure to create the activity counter still permits the preferred,
  // normally wired path to confirm. It only disables automatic fallback.
  (void)canPinActivityStart(
      canPinRxForDirectionPure(canPinOppositeDirectionPure(preferred)));
  return true;
}

static bool canPinAutodetectAndSelect() {
  canPinPutBothInputs();
  canPinDetectionMaintenanceParked = false;
  canPinDetectionActive = true;
  canPinDetectPhase = CAN_PIN_PHASE_VERIFY_PREFERRED_PURE;
  canPinLastError = CAN_PIN_ERROR_NONE;

  uint8_t stored = CAN_PIN_DIRECTION_UNKNOWN_PURE;
  (void)canPinLoadDirection(stored);
  canPinSavedDirection = stored;
  canPinDirectionPersisted = canPinDirectionValidPure(stored);
  const uint8_t preferred = canPinDirectionValidPure(stored)
      ? stored : CAN_PIN_DIRECTION_NORMAL_PURE;
  const uint8_t alternate = canPinOppositeDirectionPure(preferred);
  canPinPreferredDirection = preferred;

  T2CAN_SERIAL_PRINTF(
      "[CAN B PIN] preferred=%s saved=%s; both GPIO6/7 remain inputs\n",
      canPinDirectionName(preferred),
      canPinDirectionPersisted ? "YES" : "NO");

  if (!canPinStartPreferredProbe(preferred)) {
    canPinDetectPhase = CAN_PIN_PHASE_ERROR_PURE;
    canPinDetectionActive = false;
    return false;
  }

  for (;;) {
    if (canPinMaintenanceCheckAndPark()) return false;
    bootGuardMarkStableIfDue();
    vTaskDelay(pdMS_TO_TICKS(CAN_PIN_ACTIVITY_WINDOW_MS_PURE));

    const CanPinProbeSnapshotRuntime preferredSnapshot = canPinProbeSnapshot();
    canPinPublishProbe(preferredSnapshot, false);

    uint32_t edges = 0u;
    const bool activityRead = canPinActivityReadAndClear(edges);
    canPinAlternateEdgesLastWindow = edges;
    if (preferredSnapshot.totalValidFrames == 0u && activityRead &&
        edges >= CAN_PIN_ACTIVITY_MIN_EDGES_PURE) {
      if (canPinAlternateActivityMs < CAN_PIN_ALTERNATE_ACTIVITY_MS_PURE)
        canPinAlternateActivityMs += CAN_PIN_ACTIVITY_WINDOW_MS_PURE;
      canPinDetectPhase = CAN_PIN_PHASE_QUALIFY_ALTERNATE_PURE;
    } else {
      canPinAlternateActivityMs = 0u;
      canPinDetectPhase = preferredSnapshot.totalValidFrames == 0u
          ? CAN_PIN_PHASE_WAITING_SILENT_PURE
          : CAN_PIN_PHASE_VERIFY_PREFERRED_PURE;
    }

    const CanPinDetectDecisionPure decision = canPinPreferredDecisionPure(
        preferredSnapshot.totalValidFrames,
        preferredSnapshot.burstValidFrames,
        preferredSnapshot.distinctCount,
        canPinAlternateActivityMs);
    if (decision == CAN_PIN_DECISION_CONFIRM_PREFERRED_PURE)
      return canPinConfirmDirection(preferred);
    if (decision != CAN_PIN_DECISION_VERIFY_ALTERNATE_PURE) continue;

    T2CAN_SERIAL_PRINTF(
        "[CAN B PIN] preferred RX%d silent; alternate RX%d active for 10 s\n",
        canPinRxForDirectionPure(preferred),
        canPinRxForDirectionPure(alternate));
    if (!canPinProbeStop() || !canPinActivityStop()) {
      canPinDetectPhase = CAN_PIN_PHASE_ERROR_PURE;
      canPinDetectionActive = false;
      return false;
    }

    canPinDetectPhase = CAN_PIN_PHASE_VERIFY_ALTERNATE_PURE;
    canPinAlternateBurstFrames = 0u;
    canPinAlternateDistinctIds = 0u;
    if (!canPinProbeStart(canPinRxForDirectionPure(alternate))) {
      canPinDetectPhase = CAN_PIN_PHASE_ERROR_PURE;
      canPinDetectionActive = false;
      return false;
    }
    const uint32_t alternateStarted = (uint32_t)millis();
    for (;;) {
      if (canPinMaintenanceCheckAndPark()) return false;
      bootGuardMarkStableIfDue();
      vTaskDelay(pdMS_TO_TICKS(20));
      const CanPinProbeSnapshotRuntime alternateSnapshot = canPinProbeSnapshot();
      canPinPublishProbe(alternateSnapshot, true);
      const uint32_t elapsed = (uint32_t)((uint32_t)millis() - alternateStarted);
      const CanPinDetectDecisionPure alternateDecision =
          canPinAlternateDecisionPure(
              elapsed, alternateSnapshot.burstValidFrames,
              alternateSnapshot.distinctCount);
      if (alternateDecision == CAN_PIN_DECISION_CONFIRM_ALTERNATE_PURE)
        return canPinConfirmDirection(alternate);
      if (alternateDecision == CAN_PIN_DECISION_RETRY_PREFERRED_PURE) break;
    }

    T2CAN_SERIAL_PRINTLN(
        "[CAN B PIN] alternate validation failed; returning to preferred RX");
    if (!canPinProbeStop() || !canPinStartPreferredProbe(preferred)) {
      canPinDetectPhase = CAN_PIN_PHASE_ERROR_PURE;
      canPinDetectionActive = false;
      return false;
    }
  }
}

#else

static bool canPinAutodetectAndSelect() {
  canTwaiRuntimeTxPin = CAN_TX;
  canTwaiRuntimeRxPin = CAN_RX;
  canPinSavedDirection = CAN_PIN_DIRECTION_NORMAL_PURE;
  canPinPreferredDirection = CAN_PIN_DIRECTION_NORMAL_PURE;
  canPinConfirmedDirection = CAN_PIN_DIRECTION_NORMAL_PURE;
  canPinDirectionPersisted = false;
  canPinDetectPhase = CAN_PIN_PHASE_FIXED_PURE;
  canPinDetectionActive = false;
  return true;
}

#endif

