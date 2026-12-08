#pragma once
#include <stdint.h>
#include <string.h>

// TLSSC NO-REBOOT REPLAY (pure logic)
//
// A stock 0x331 only reappears once the head unit has finished booting, so the
// read-modify-resend restore path cannot cover the first seconds of a vehicle
// power cycle. The replay path re-sends the last patched payload at 10 Hz for
// at most 60 s after the target bus first shows traffic, and hands control
// back to the read-modify-resend path as soon as a stock 0x331 is observed.
//
// The window anchor is the first frame seen on the target bus, not boot time:
// a silent bus means the head unit is still down and replaying would be blind.
//
// Bus mapping:
//   CAN B / TWAI      -> standard Model 3 / Y chassis (0x331 on Chassis CAN)
//   CAN A / MCP2515   -> Model YL and Model S 2017 party (0x331 on Party CAN)
//
// No Arduino, NVS or CAN dependency: this header is exercised from host tests.

static constexpr uint32_t TLSSC_REPLAY_WINDOW_MS_PURE = 60000u;
static constexpr uint32_t TLSSC_REPLAY_INTERVAL_MS_PURE = 100u;
static constexpr uint32_t TLSSC_REPLAY_STOCK_YIELD_MS_PURE = 2000u;
static constexpr uint32_t TLSSC_REPLAY_STOCK_GAP_DIAG_MS_PURE = 15000u;
static constexpr uint16_t TLSSC_REPLAY_MAX_FRAMES_PURE = 600u;
static constexpr uint8_t TLSSC_REPLAY_TX_FAIL_LIMIT_PURE = 3u;
static constexpr uint8_t TLSSC_REPLAY_CACHE_VERSION_PURE = 2u;
static constexpr uint8_t TLSSC_REPLAY_CACHE_BYTES_PURE = 13u;
static constexpr uint32_t TLSSC_REPLAY_WAKE_SLEEP_MS_PURE = 10000u;
static constexpr uint32_t TLSSC_REPLAY_WAKE_STOCK_QUIET_MS_PURE = 6000u;
static constexpr uint32_t TLSSC_REPLAY_WAKE_BUS_ALIVE_MS_PURE = 1000u;
static constexpr uint8_t TLSSC_REPLAY_WAKE_MAX_WINDOWS_PURE = 3u;
static constexpr uint32_t TLSSC_REPLAY_FAST_WINDOW_MS_PURE = 5000u;
static constexpr uint32_t TLSSC_REPLAY_FAST_INTERVAL_MS_PURE = 50u;
static constexpr uint16_t TLSSC_REPLAY_FAST_MAX_FRAMES_PURE = 650u;

// User-selectable no-reboot strategies. Strategy 1 preserves the complete R9
// behavior and remains the default. Strategies 2/3 adapt the public
// eapnr3/eapnr5 wake policies. Strategy 4 keeps only the stock-frame
// read/modify/retransmit path used by Flipper Tesla. Strategy 5 adapts the
// public two-stage high-priority cadence while restoring the intended finite
// 60 s / 650-frame stop that is missing from that implementation.
enum TlsscNoRebootStrategyPure : uint8_t {
  TLSSC_NOREBOOT_R9_CONSERVATIVE_PURE = 1,
  TLSSC_NOREBOOT_WAKE_ONCE_PURE = 2,
  TLSSC_NOREBOOT_WAKE_REARM_PURE = 3,
  TLSSC_NOREBOOT_STOCK_FOLLOW_PURE = 4,
  TLSSC_NOREBOOT_HIGH_PRIORITY_PURE = 5,
};
static constexpr uint8_t TLSSC_NOREBOOT_DEFAULT_PURE =
    TLSSC_NOREBOOT_R9_CONSERVATIVE_PURE;

enum TlsscReplayBusPure : uint8_t {
  TLSSC_REPLAY_BUS_NONE_PURE = 0,
  TLSSC_REPLAY_BUS_CAN_B_PURE = 1,  // Standard 3/Y chassis (TWAI)
  TLSSC_REPLAY_BUS_CAN_A_PURE = 2   // Model YL / S 2017 party (MCP2515)
};

enum TlsscReplayStateCodePure : uint8_t {
  TLSSC_REPLAY_IDLE_PURE = 0,    // no cache, gate closed, or waiting to arm
  TLSSC_REPLAY_ARMED_PURE = 1,   // armed, waiting for the first bus frame
  TLSSC_REPLAY_ACTIVE_PURE = 2,  // replay window open
  TLSSC_REPLAY_DONE_PURE = 3,    // window closed for this boot
  TLSSC_REPLAY_YIELD_PURE = 4    // stock 0x331 present, waiting for 2 s silence
};

enum TlsscReplayStopPure : uint8_t {
  TLSSC_REPLAY_STOP_NONE_PURE = 0,
  TLSSC_REPLAY_STOP_DISABLED_PURE = 1,
  TLSSC_REPLAY_STOP_NO_CACHE_PURE = 2,
  TLSSC_REPLAY_STOP_BUS_MISMATCH_PURE = 3,
  TLSSC_REPLAY_STOP_WINDOW_PURE = 4,
  TLSSC_REPLAY_STOP_FRAME_BUDGET_PURE = 5,
  TLSSC_REPLAY_STOP_TOPOLOGY_PURE = 6,
  TLSSC_REPLAY_STOP_PROFILE_MISMATCH_PURE = 7,
  TLSSC_REPLAY_STOP_EPOCH_CHANGED_PURE = 8,
  TLSSC_REPLAY_STOP_TX_FAILURE_PURE = 9,
  TLSSC_REPLAY_STOP_STOCK_PURE = 10,
};

enum TlsscReplayTxOutcomePure : uint8_t {
  TLSSC_REPLAY_TX_ENQUEUED_PURE = 0,
  TLSSC_REPLAY_TX_BUSY_PURE = 1,
  TLSSC_REPLAY_TX_GATED_PURE = 2,
  TLSSC_REPLAY_TX_FAILED_PURE = 3
};

enum TlsscReplayStockActionPure : uint8_t {
  TLSSC_REPLAY_STOCK_YIELD_PURE = 0,
  TLSSC_REPLAY_STOCK_STOP_PURE = 1,
  TLSSC_REPLAY_STOCK_REACTIVE_ONLY_PURE = 2,
};

struct TlsscReplayStatePure {
  uint8_t state;
  uint8_t bus;
  uint8_t dlc;
  uint8_t stopReason;
  uint8_t strategy;
  uint8_t windows;
  uint16_t frames;
  uint16_t yields;
  uint32_t windowStartMs;
  uint32_t lastTxMs;
  uint32_t lastStockMs;
  uint8_t data[8];
};

static inline uint8_t tlsscNoRebootStrategySanitizePure(uint8_t strategy) {
  return strategy >= (uint8_t)TLSSC_NOREBOOT_R9_CONSERVATIVE_PURE &&
                 strategy <= (uint8_t)TLSSC_NOREBOOT_HIGH_PRIORITY_PURE
             ? strategy
             : TLSSC_NOREBOOT_DEFAULT_PURE;
}

static inline const char *tlsscNoRebootStrategyNamePure(uint8_t strategy) {
  switch (tlsscNoRebootStrategySanitizePure(strategy)) {
    case TLSSC_NOREBOOT_R9_CONSERVATIVE_PURE: return "R9_CONSERVATIVE";
    case TLSSC_NOREBOOT_WAKE_ONCE_PURE: return "WAKE_ONCE";
    case TLSSC_NOREBOOT_WAKE_REARM_PURE: return "WAKE_REARM";
    case TLSSC_NOREBOOT_STOCK_FOLLOW_PURE: return "STOCK_FOLLOW";
    case TLSSC_NOREBOOT_HIGH_PRIORITY_PURE: return "HIGH_PRIORITY";
    default: return "R9_CONSERVATIVE";
  }
}

static inline bool tlsscNoRebootStrategyProactivePure(uint8_t strategy) {
  return tlsscNoRebootStrategySanitizePure(strategy) !=
      (uint8_t)TLSSC_NOREBOOT_STOCK_FOLLOW_PURE;
}

static inline bool tlsscNoRebootStrategyWakeAwarePure(uint8_t strategy) {
  const uint8_t clean = tlsscNoRebootStrategySanitizePure(strategy);
  return clean == (uint8_t)TLSSC_NOREBOOT_WAKE_ONCE_PURE ||
      clean == (uint8_t)TLSSC_NOREBOOT_WAKE_REARM_PURE;
}

static inline bool tlsscNoRebootStrategyRearmsPure(uint8_t strategy) {
  return tlsscNoRebootStrategySanitizePure(strategy) ==
      (uint8_t)TLSSC_NOREBOOT_WAKE_REARM_PURE;
}

static inline uint8_t tlsscReplayStockActionPure(uint8_t strategy) {
  switch (tlsscNoRebootStrategySanitizePure(strategy)) {
    case TLSSC_NOREBOOT_WAKE_ONCE_PURE:
      return TLSSC_REPLAY_STOCK_STOP_PURE;
    case TLSSC_NOREBOOT_STOCK_FOLLOW_PURE:
      return TLSSC_REPLAY_STOCK_REACTIVE_ONLY_PURE;
    default:
      return TLSSC_REPLAY_STOCK_YIELD_PURE;
  }
}

static inline bool tlsscReplayRearmEligiblePure(
    uint8_t strategy, uint8_t state, uint8_t stopReason, uint8_t windows,
    uint32_t busAgeMs, uint32_t stockRx, uint32_t stockRxAtWindowStart,
    uint32_t stockAgeMs) {
  if (!tlsscNoRebootStrategyRearmsPure(strategy) ||
      state != (uint8_t)TLSSC_REPLAY_DONE_PURE ||
      windows >= TLSSC_REPLAY_WAKE_MAX_WINDOWS_PURE)
    return false;
  if (stopReason != (uint8_t)TLSSC_REPLAY_STOP_WINDOW_PURE &&
      stopReason != (uint8_t)TLSSC_REPLAY_STOP_FRAME_BUDGET_PURE)
    return false;
  return busAgeMs <= TLSSC_REPLAY_WAKE_BUS_ALIVE_MS_PURE &&
      stockRx > stockRxAtWindowStart &&
      stockAgeMs >= TLSSC_REPLAY_WAKE_STOCK_QUIET_MS_PURE;
}

static inline uint32_t tlsscReplayStockYieldMsPure(uint8_t strategy) {
  return tlsscNoRebootStrategyWakeAwarePure(strategy)
      ? TLSSC_REPLAY_WAKE_STOCK_QUIET_MS_PURE
      : TLSSC_REPLAY_STOCK_YIELD_MS_PURE;
}

static inline uint16_t tlsscReplayMaxFramesPure(uint8_t strategy) {
  return tlsscNoRebootStrategySanitizePure(strategy) ==
             (uint8_t)TLSSC_NOREBOOT_HIGH_PRIORITY_PURE
      ? TLSSC_REPLAY_FAST_MAX_FRAMES_PURE
      : TLSSC_REPLAY_MAX_FRAMES_PURE;
}

static inline uint32_t tlsscReplayIntervalMsPure(
    uint8_t strategy, uint32_t windowAgeMs) {
  return tlsscNoRebootStrategySanitizePure(strategy) ==
                 (uint8_t)TLSSC_NOREBOOT_HIGH_PRIORITY_PURE &&
             windowAgeMs < TLSSC_REPLAY_FAST_WINDOW_MS_PURE
      ? TLSSC_REPLAY_FAST_INTERVAL_MS_PURE
      : TLSSC_REPLAY_INTERVAL_MS_PURE;
}

static inline const char *tlsscReplayStateNamePure(uint8_t state) {
  switch (state) {
    case TLSSC_REPLAY_IDLE_PURE: return "IDLE";
    case TLSSC_REPLAY_ARMED_PURE: return "ARMED";
    case TLSSC_REPLAY_ACTIVE_PURE: return "ACTIVE";
    case TLSSC_REPLAY_YIELD_PURE: return "YIELD";
    case TLSSC_REPLAY_DONE_PURE: return "DONE";
    default: return "UNKNOWN";
  }
}

static inline const char *tlsscReplayStopNamePure(uint8_t reason) {
  switch (reason) {
    case TLSSC_REPLAY_STOP_NONE_PURE: return "NONE";
    case TLSSC_REPLAY_STOP_DISABLED_PURE: return "DISABLED";
    case TLSSC_REPLAY_STOP_NO_CACHE_PURE: return "NO_CACHE";
    case TLSSC_REPLAY_STOP_BUS_MISMATCH_PURE: return "BUS_MISMATCH";
    case TLSSC_REPLAY_STOP_WINDOW_PURE: return "WINDOW";
    case TLSSC_REPLAY_STOP_FRAME_BUDGET_PURE: return "FRAME_BUDGET";
    case TLSSC_REPLAY_STOP_TOPOLOGY_PURE: return "TOPOLOGY";
    case TLSSC_REPLAY_STOP_PROFILE_MISMATCH_PURE: return "PROFILE_MISMATCH";
    case TLSSC_REPLAY_STOP_EPOCH_CHANGED_PURE: return "EPOCH_CHANGED";
    case TLSSC_REPLAY_STOP_TX_FAILURE_PURE: return "TX_FAILURE";
    case TLSSC_REPLAY_STOP_STOCK_PURE: return "STOCK";
    default: return "UNKNOWN";
  }
}

static inline bool tlsscReplayTxConsumesBudgetPure(uint8_t outcome) {
  return outcome == (uint8_t)TLSSC_REPLAY_TX_ENQUEUED_PURE;
}

static inline bool tlsscReplayTxFailureStopsPure(uint8_t consecutiveFailures) {
  return consecutiveFailures >= TLSSC_REPLAY_TX_FAIL_LIMIT_PURE;
}

static inline bool tlsscReplayStockGapDiagnosticPure(uint32_t previousStockMs,
                                                     uint32_t now) {
  return previousStockMs != 0u &&
      (uint32_t)(now - previousStockMs) >= TLSSC_REPLAY_STOCK_GAP_DIAG_MS_PURE;
}

static inline void tlsscReplayStateResetPure(TlsscReplayStatePure &s) {
  memset(&s, 0, sizeof(s));
  s.state = (uint8_t)TLSSC_REPLAY_IDLE_PURE;
  s.stopReason = (uint8_t)TLSSC_REPLAY_STOP_NONE_PURE;
  s.strategy = TLSSC_NOREBOOT_DEFAULT_PURE;
}

static inline uint8_t tlsscReplayBusForTopologyPure(bool ylTopology) {
  return ylTopology ? (uint8_t)TLSSC_REPLAY_BUS_CAN_A_PURE
                    : (uint8_t)TLSSC_REPLAY_BUS_CAN_B_PURE;
}

// Banned Car is deliberately not part of this gate. It is a separate storage
// slot and is forced off on Model YL / S 2017, so requiring it would silently
// disable replay for every YL / S vehicle while adding nothing on 3 / Y.
static inline bool tlsscReplayGatePure(bool noRebootEnabled, bool restoreEnabled) {
  return noRebootEnabled && restoreEnabled;
}

// Cache record layout: [version][dlc][bus][profile][valid][data 8].
// Version 2 deliberately invalidates the older unbound record. A payload
// learned on one vehicle profile must never be replayed after a profile change.
static inline bool tlsscReplayCachePackPure(uint8_t out[TLSSC_REPLAY_CACHE_BYTES_PURE],
                                            uint8_t bus, uint8_t profile,
                                            const uint8_t *data, uint8_t dlc) {
  if (!out || !data || dlc < 1u || dlc > 8u) return false;
  if (profile == 0u) return false;
  if (bus != (uint8_t)TLSSC_REPLAY_BUS_CAN_A_PURE &&
      bus != (uint8_t)TLSSC_REPLAY_BUS_CAN_B_PURE)
    return false;
  memset(out, 0, TLSSC_REPLAY_CACHE_BYTES_PURE);
  out[0] = TLSSC_REPLAY_CACHE_VERSION_PURE;
  out[1] = dlc;
  out[2] = bus;
  out[3] = profile;
  out[4] = 1u;
  memcpy(out + 5, data, dlc);
  return true;
}

static inline bool tlsscReplayCacheUnpackPure(
    const uint8_t in[TLSSC_REPLAY_CACHE_BYTES_PURE], uint8_t &bus,
    uint8_t &profile, uint8_t *data, uint8_t &dlc) {
  if (!in || !data) return false;
  if (in[0] != TLSSC_REPLAY_CACHE_VERSION_PURE) return false;
  if (in[4] == 0u) return false;
  const uint8_t storedDlc = in[1];
  if (storedDlc < 1u || storedDlc > 8u) return false;
  const uint8_t storedBus = in[2];
  const uint8_t storedProfile = in[3];
  if (storedProfile == 0u) return false;
  if (storedBus != (uint8_t)TLSSC_REPLAY_BUS_CAN_A_PURE &&
      storedBus != (uint8_t)TLSSC_REPLAY_BUS_CAN_B_PURE)
    return false;
  bus = storedBus;
  profile = storedProfile;
  dlc = storedDlc;
  memcpy(data, in + 5, storedDlc);
  return true;
}

static inline bool tlsscReplayCacheMatchesPure(uint8_t storedBus,
                                               uint8_t storedProfile,
                                               uint8_t expectedBus,
                                               uint8_t expectedProfile) {
  return storedBus == expectedBus && storedProfile == expectedProfile;
}

static inline bool tlsscReplayArmStrategyPure(
    TlsscReplayStatePure &s, uint8_t strategy, uint8_t bus,
    const uint8_t *data, uint8_t dlc, uint32_t now) {
  if (!data || dlc < 1u || dlc > 8u) return false;
  if (bus != (uint8_t)TLSSC_REPLAY_BUS_CAN_A_PURE &&
      bus != (uint8_t)TLSSC_REPLAY_BUS_CAN_B_PURE)
    return false;
  tlsscReplayStateResetPure(s);
  s.strategy = tlsscNoRebootStrategySanitizePure(strategy);
  s.bus = bus;
  s.dlc = dlc;
  memcpy(s.data, data, dlc);
  s.state = (uint8_t)TLSSC_REPLAY_ARMED_PURE;
  // Allow the first ACTIVE tick to transmit immediately.
  s.lastTxMs = now - TLSSC_REPLAY_INTERVAL_MS_PURE;
  return true;
}

static inline bool tlsscReplayArmPure(TlsscReplayStatePure &s, uint8_t bus,
                                      const uint8_t *data, uint8_t dlc,
                                      uint32_t now) {
  return tlsscReplayArmStrategyPure(
      s, TLSSC_NOREBOOT_DEFAULT_PURE, bus, data, dlc, now);
}

// First frame on the target bus opens the replay window.
static inline void tlsscReplayBusFramePure(TlsscReplayStatePure &s, uint32_t now) {
  if (s.state != (uint8_t)TLSSC_REPLAY_ARMED_PURE) return;
  s.state = (uint8_t)TLSSC_REPLAY_ACTIVE_PURE;
  s.windowStartMs = now;
  s.lastTxMs = now - TLSSC_REPLAY_INTERVAL_MS_PURE;
}

static inline void tlsscReplayStopPure(TlsscReplayStatePure &s, uint8_t reason) {
  if (s.state == (uint8_t)TLSSC_REPLAY_IDLE_PURE) return;
  if (s.state == (uint8_t)TLSSC_REPLAY_DONE_PURE) return;
  s.state = (uint8_t)TLSSC_REPLAY_DONE_PURE;
  s.stopReason = reason;
}

// For replay strategies that yield, stock 0x331 pauses replay. Strategy 1/5
// waits 2 s; Strategy 3 waits 6 s. Strategy 2 is stopped by the runtime on the
// first stock frame, and Strategy 4 never enters proactive replay.
static inline void tlsscReplayYieldPure(TlsscReplayStatePure &s, uint32_t now) {
  if (s.state == (uint8_t)TLSSC_REPLAY_IDLE_PURE) return;
  if (s.state == (uint8_t)TLSSC_REPLAY_DONE_PURE) return;
  if (s.state == (uint8_t)TLSSC_REPLAY_ARMED_PURE) {
    // The head unit is already transmitting before the window opened, so this
    // frame anchors the window instead of a first bus frame.
    tlsscReplayBusFramePure(s, now);
  }
  if (s.state != (uint8_t)TLSSC_REPLAY_ACTIVE_PURE &&
      s.state != (uint8_t)TLSSC_REPLAY_YIELD_PURE)
    return;
  s.state = (uint8_t)TLSSC_REPLAY_YIELD_PURE;
  s.lastStockMs = now;
  if (s.yields < 0xFFFFu) s.yields++;
}

// Returns true when this tick should make a transmit attempt. The caller owns
// the actual send and must always call tlsscReplayMarkAttemptPure() afterwards,
// otherwise a blocked gate would retry at loop rate instead of 10 Hz.
static inline bool tlsscReplayTickPure(TlsscReplayStatePure &s, uint32_t now) {
  if (s.state == (uint8_t)TLSSC_REPLAY_YIELD_PURE) {
    if (s.frames >= tlsscReplayMaxFramesPure(s.strategy)) {
      tlsscReplayStopPure(s, (uint8_t)TLSSC_REPLAY_STOP_FRAME_BUDGET_PURE);
      return false;
    }
    if ((uint32_t)(now - s.windowStartMs) >= TLSSC_REPLAY_WINDOW_MS_PURE) {
      tlsscReplayStopPure(s, (uint8_t)TLSSC_REPLAY_STOP_WINDOW_PURE);
      return false;
    }
    if ((uint32_t)(now - s.lastStockMs) <
        tlsscReplayStockYieldMsPure(s.strategy))
      return false;
    s.state = (uint8_t)TLSSC_REPLAY_ACTIVE_PURE;
    s.lastTxMs = now - TLSSC_REPLAY_INTERVAL_MS_PURE;
  }
  if (s.state != (uint8_t)TLSSC_REPLAY_ACTIVE_PURE) return false;
  if (s.frames >= tlsscReplayMaxFramesPure(s.strategy)) {
    tlsscReplayStopPure(s, (uint8_t)TLSSC_REPLAY_STOP_FRAME_BUDGET_PURE);
    return false;
  }
  if ((uint32_t)(now - s.windowStartMs) >= TLSSC_REPLAY_WINDOW_MS_PURE) {
    tlsscReplayStopPure(s, (uint8_t)TLSSC_REPLAY_STOP_WINDOW_PURE);
    return false;
  }
  const uint32_t age = (uint32_t)(now - s.windowStartMs);
  if ((uint32_t)(now - s.lastTxMs) <
      tlsscReplayIntervalMsPure(s.strategy, age))
    return false;
  return true;
}

// Counts the attempt, not the result: the frame budget bounds bus traffic.
static inline void tlsscReplayMarkAttemptPure(TlsscReplayStatePure &s,
                                              uint32_t now) {
  s.lastTxMs = now;
  if (s.frames < 0xFFFFu) s.frames++;
}

static inline bool tlsscReplayWindowOpenPure(const TlsscReplayStatePure &s) {
  return s.state == (uint8_t)TLSSC_REPLAY_ACTIVE_PURE;
}
