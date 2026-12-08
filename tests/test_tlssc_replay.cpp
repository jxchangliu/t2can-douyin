#include <cassert>
#include <cstdint>
#include <cstring>
#include <iostream>

#include "../source/T2CAN-Universal-v3.30.3-LP_YL/tlssc_replay_pure.h"

static void sendDue(TlsscReplayStatePure &state, uint32_t now) {
  assert(tlsscReplayTickPure(state, now));
  tlsscReplayMarkAttemptPure(state, now);
}

int main() {
  TlsscReplayStatePure state = {};
  tlsscReplayStateResetPure(state);
  assert(state.state == TLSSC_REPLAY_IDLE_PURE);
  assert(tlsscReplayBusForTopologyPure(false) == TLSSC_REPLAY_BUS_CAN_B_PURE);
  assert(tlsscReplayBusForTopologyPure(true) == TLSSC_REPLAY_BUS_CAN_A_PURE);
  assert(tlsscNoRebootStrategySanitizePure(0u) ==
      TLSSC_NOREBOOT_R9_CONSERVATIVE_PURE);
  assert(tlsscNoRebootStrategySanitizePure(5u) ==
      TLSSC_NOREBOOT_HIGH_PRIORITY_PURE);
  assert(tlsscNoRebootStrategySanitizePure(6u) ==
      TLSSC_NOREBOOT_R9_CONSERVATIVE_PURE);
  assert(std::strcmp(tlsscNoRebootStrategyNamePure(1u),
                     "R9_CONSERVATIVE") == 0);
  assert(std::strcmp(tlsscNoRebootStrategyNamePure(2u), "WAKE_ONCE") == 0);
  assert(std::strcmp(tlsscNoRebootStrategyNamePure(3u), "WAKE_REARM") == 0);
  assert(std::strcmp(tlsscNoRebootStrategyNamePure(4u), "STOCK_FOLLOW") == 0);
  assert(std::strcmp(tlsscNoRebootStrategyNamePure(5u), "HIGH_PRIORITY") == 0);
  assert(tlsscNoRebootStrategyProactivePure(1u));
  assert(!tlsscNoRebootStrategyProactivePure(4u));
  assert(tlsscNoRebootStrategyWakeAwarePure(2u));
  assert(tlsscNoRebootStrategyWakeAwarePure(3u));
  assert(!tlsscNoRebootStrategyWakeAwarePure(1u));
  assert(!tlsscNoRebootStrategyRearmsPure(2u));
  assert(tlsscNoRebootStrategyRearmsPure(3u));
  assert(tlsscReplayStockActionPure(1u) == TLSSC_REPLAY_STOCK_YIELD_PURE);
  assert(tlsscReplayStockActionPure(2u) == TLSSC_REPLAY_STOCK_STOP_PURE);
  assert(tlsscReplayStockActionPure(4u) ==
      TLSSC_REPLAY_STOCK_REACTIVE_ONLY_PURE);
  assert(tlsscReplayStockYieldMsPure(1u) == 2000u);
  assert(tlsscReplayStockYieldMsPure(3u) == 6000u);
  assert(tlsscReplayIntervalMsPure(5u, 4999u) == 50u);
  assert(tlsscReplayIntervalMsPure(5u, 5000u) == 100u);
  assert(tlsscReplayMaxFramesPure(5u) == 650u);
  assert(tlsscReplayRearmEligiblePure(
      3u, TLSSC_REPLAY_DONE_PURE, TLSSC_REPLAY_STOP_WINDOW_PURE, 1u,
      100u, 2u, 1u, 6000u));
  assert(!tlsscReplayRearmEligiblePure(
      2u, TLSSC_REPLAY_DONE_PURE, TLSSC_REPLAY_STOP_WINDOW_PURE, 1u,
      100u, 2u, 1u, 6000u));
  assert(!tlsscReplayRearmEligiblePure(
      3u, TLSSC_REPLAY_DONE_PURE, TLSSC_REPLAY_STOP_WINDOW_PURE, 3u,
      100u, 2u, 1u, 6000u));
  assert(!tlsscReplayRearmEligiblePure(
      3u, TLSSC_REPLAY_DONE_PURE, TLSSC_REPLAY_STOP_TX_FAILURE_PURE, 1u,
      100u, 2u, 1u, 6000u));
  assert(!tlsscReplayRearmEligiblePure(
      3u, TLSSC_REPLAY_DONE_PURE, TLSSC_REPLAY_STOP_WINDOW_PURE, 1u,
      1001u, 2u, 1u, 6000u));

  uint8_t payload[8] = {0x1B, 1, 2, 3, 4, 5, 6, 7};
  uint8_t packed[TLSSC_REPLAY_CACHE_BYTES_PURE] = {};
  assert(tlsscReplayCachePackPure(
      packed, TLSSC_REPLAY_BUS_CAN_B_PURE, 5u, payload, 6u));
  assert(!tlsscReplayCachePackPure(
      packed, TLSSC_REPLAY_BUS_NONE_PURE, 5u, payload, 6u));
  assert(!tlsscReplayCachePackPure(
      packed, TLSSC_REPLAY_BUS_CAN_B_PURE, 0u, payload, 6u));

  assert(tlsscReplayCachePackPure(
      packed, TLSSC_REPLAY_BUS_CAN_B_PURE, 5u, payload, 6u));
  uint8_t bus = 0, profile = 0, dlc = 0, unpacked[8] = {};
  assert(tlsscReplayCacheUnpackPure(
      packed, bus, profile, unpacked, dlc));
  assert(bus == TLSSC_REPLAY_BUS_CAN_B_PURE && profile == 5u && dlc == 6u);
  assert(std::memcmp(payload, unpacked, 6u) == 0);
  assert(tlsscReplayCacheMatchesPure(bus, profile,
      TLSSC_REPLAY_BUS_CAN_B_PURE, 5u));
  assert(!tlsscReplayCacheMatchesPure(bus, profile,
      TLSSC_REPLAY_BUS_CAN_B_PURE, 4u));

  assert(tlsscReplayTxConsumesBudgetPure(TLSSC_REPLAY_TX_ENQUEUED_PURE));
  assert(!tlsscReplayTxConsumesBudgetPure(TLSSC_REPLAY_TX_BUSY_PURE));
  assert(!tlsscReplayTxConsumesBudgetPure(TLSSC_REPLAY_TX_GATED_PURE));
  assert(!tlsscReplayTxConsumesBudgetPure(TLSSC_REPLAY_TX_FAILED_PURE));
  assert(!tlsscReplayTxFailureStopsPure(2u));
  assert(tlsscReplayTxFailureStopsPure(3u));
  assert(!tlsscReplayStockGapDiagnosticPure(1000u, 15999u));
  assert(tlsscReplayStockGapDiagnosticPure(1000u, 16000u));

  assert(tlsscReplayGatePure(true, true));
  assert(!tlsscReplayGatePure(true, false));
  assert(!tlsscReplayGatePure(false, true));

  assert(tlsscReplayArmPure(
      state, TLSSC_REPLAY_BUS_CAN_B_PURE, payload, 6u, 1000u));
  assert(state.state == TLSSC_REPLAY_ARMED_PURE);
  assert(!tlsscReplayTickPure(state, 1000u));

  tlsscReplayBusFramePure(state, 1500u);
  assert(state.state == TLSSC_REPLAY_ACTIVE_PURE);
  sendDue(state, 1500u);
  assert(state.frames == 1u);
  assert(!tlsscReplayTickPure(state, 1599u));
  sendDue(state, 1600u);

  tlsscReplayYieldPure(state, 1650u);
  assert(state.state == TLSSC_REPLAY_YIELD_PURE);
  assert(!tlsscReplayTickPure(state, 3649u));
  sendDue(state, 3650u);

  TlsscReplayStatePure budget = {};
  assert(tlsscReplayArmPure(
      budget, TLSSC_REPLAY_BUS_CAN_B_PURE, payload, 6u, 10000u));
  tlsscReplayBusFramePure(budget, 10000u);
  budget.frames = TLSSC_REPLAY_MAX_FRAMES_PURE;
  assert(!tlsscReplayTickPure(budget, 10000u));
  assert(budget.stopReason == TLSSC_REPLAY_STOP_FRAME_BUDGET_PURE);

  TlsscReplayStatePure window = {};
  assert(tlsscReplayArmPure(
      window, TLSSC_REPLAY_BUS_CAN_B_PURE, payload, 6u, 20000u));
  tlsscReplayBusFramePure(window, 20000u);
  assert(!tlsscReplayTickPure(
      window, 20000u + TLSSC_REPLAY_WINDOW_MS_PURE));
  assert(window.stopReason == TLSSC_REPLAY_STOP_WINDOW_PURE);

  TlsscReplayStatePure fast = {};
  assert(tlsscReplayArmStrategyPure(
      fast, TLSSC_NOREBOOT_HIGH_PRIORITY_PURE,
      TLSSC_REPLAY_BUS_CAN_B_PURE, payload, 6u, 30000u));
  tlsscReplayBusFramePure(fast, 30000u);
  sendDue(fast, 30000u);
  assert(!tlsscReplayTickPure(fast, 30049u));
  sendDue(fast, 30050u);
  fast.frames = TLSSC_REPLAY_FAST_MAX_FRAMES_PURE;
  assert(!tlsscReplayTickPure(fast, 30100u));
  assert(fast.stopReason == TLSSC_REPLAY_STOP_FRAME_BUDGET_PURE);

  std::cout << "TLSSC_REPLAY_R10_MULTI_STRATEGY_TEST_OK\n";
  return 0;
}
