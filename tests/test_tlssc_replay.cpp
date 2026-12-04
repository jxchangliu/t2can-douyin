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
  assert(tlsscReplayIntervalPure(state, 1000u) == 100u);
  assert(tlsscReplayFrameFreshPure(1000u, 900u));
  assert(!tlsscReplayFrameFreshPure(1000u, 899u));
  assert(tlsscReplayWakeGapPure(1000u, 7000u));
  assert(!tlsscReplayWakeGapPure(1000u, 6999u));
  assert(tlsscReplayStockRenewPure(1000u, 7000u));
  assert(!tlsscReplayStockRenewPure(1000u, 6999u));
  assert(tlsscReplayCounterAdvancedPure(9u, 10u));
  assert(tlsscReplayCounterAdvancedPure(0xFFFFFFFFu, 0u));
  assert(!tlsscReplayCounterAdvancedPure(10u, 0u));
  assert(!tlsscReplayCounterAdvancedPure(10u, 10u));

  uint8_t payload[8] = {0x1B, 1, 2, 3, 4, 5, 6, 7};
  uint8_t packed[TLSSC_REPLAY_CACHE_BYTES_PURE] = {};
  assert(tlsscReplayCachePackPure(
      packed, TLSSC_REPLAY_BUS_CAN_B_PURE, payload, 6u));
  uint8_t bus = 0, dlc = 0, unpacked[8] = {};
  assert(tlsscReplayCacheUnpackPure(packed, bus, unpacked, dlc));
  assert(bus == TLSSC_REPLAY_BUS_CAN_B_PURE && dlc == 6u);
  assert(std::memcmp(payload, unpacked, 6u) == 0);

  tlsscReplayStateResetPure(state);
  assert(tlsscReplayArmPure(
      state, TLSSC_REPLAY_BUS_CAN_B_PURE, payload, 6u, 1000u));
  assert(state.state == TLSSC_REPLAY_ARMED_PURE);
  assert(state.wakes == 1u && state.cycleFrames == 0u);
  tlsscReplayBusFramePure(state, 1000u);
  assert(tlsscReplayIntervalPure(state, 1000u) == 50u);
  sendDue(state, 1000u);
  assert(state.frames == 1u && state.cycleFrames == 1u);
  assert(!tlsscReplayTickPure(state, 1049u));
  sendDue(state, 1050u);
  sendDue(state, 1100u);
  sendDue(state, 1150u);
  sendDue(state, 1200u);
  assert(state.frames == 5u);
  // The first five seconds use P4's 20 Hz wake cadence, then settle at 10 Hz.
  state.lastTxMs = 5950u;
  assert(tlsscReplayIntervalPure(state, 5999u) == 50u);
  assert(tlsscReplayIntervalPure(state, 6000u) == 100u);
  assert(!tlsscReplayTickPure(state, 5999u));
  assert(!tlsscReplayTickPure(state, 6049u));
  sendDue(state, 6050u);

  tlsscReplayYieldPure(state, 6100u);
  assert(state.state == TLSSC_REPLAY_YIELD_PURE);
  assert(!tlsscReplayTickPure(state, 8099u));
  sendDue(state, 8100u);

  assert(tlsscReplayRenewPure(
      state, TLSSC_REPLAY_BUS_CAN_B_PURE, payload, 6u, 9000u));
  assert(state.renews == 1u && state.wakes == 1u);
  assert(state.frames == 0u && state.cycleFrames == 0u);
  tlsscReplayBusFramePure(state, 9000u);
  sendDue(state, 9000u);

  assert(tlsscReplayArmPure(
      state, TLSSC_REPLAY_BUS_CAN_B_PURE, payload, 6u, 70000u));
  assert(state.wakes == 2u && state.renews == 1u);
  assert(state.cycleFrames == 0u);

  tlsscReplayBusFramePure(state, 70000u);
  state.frames = TLSSC_REPLAY_MAX_FRAMES_PURE;
  assert(!tlsscReplayTickPure(state, 70000u));
  assert(state.stopReason == TLSSC_REPLAY_STOP_FRAME_BUDGET_PURE);

  assert(tlsscReplayArmPure(
      state, TLSSC_REPLAY_BUS_CAN_B_PURE, payload, 6u, 80000u));
  tlsscReplayBusFramePure(state, 80000u);
  assert(!tlsscReplayTickPure(
      state, 80000u + TLSSC_REPLAY_WINDOW_MS_PURE));
  assert(state.stopReason == TLSSC_REPLAY_STOP_WINDOW_PURE);

  // End-to-end cadence: 20 Hz for the first 5 s, then 10 Hz, with the P4
  // 600-frame cap terminating the window before any unbounded replay occurs.
  TlsscReplayStatePure cadence = {};
  tlsscReplayStateResetPure(cadence);
  assert(tlsscReplayArmPure(
      cadence, TLSSC_REPLAY_BUS_CAN_B_PURE, payload, 6u, 100000u));
  tlsscReplayBusFramePure(cadence, 100000u);
  for (uint32_t t = 100000u;
       t <= 100000u + TLSSC_REPLAY_WINDOW_MS_PURE; t += 10u) {
    if (tlsscReplayTickPure(cadence, t))
      tlsscReplayMarkAttemptPure(cadence, t);
  }
  assert(cadence.frames == TLSSC_REPLAY_MAX_FRAMES_PURE);
  assert(cadence.stopReason == TLSSC_REPLAY_STOP_FRAME_BUDGET_PURE);

  tlsscReplayFailPure(state, TLSSC_REPLAY_STOP_NO_CACHE_PURE);
  assert(state.state == TLSSC_REPLAY_DONE_PURE);
  assert(state.stopReason == TLSSC_REPLAY_STOP_NO_CACHE_PURE);

  assert(tlsscReplayGatePure(true, true));
  assert(!tlsscReplayGatePure(true, false));
  assert(!tlsscReplayGatePure(false, true));

  std::cout << "TLSSC_REPLAY_HOST_TEST_OK\n";
  return 0;
}
