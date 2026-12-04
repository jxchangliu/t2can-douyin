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
  assert(tlsscReplayIntervalPure(0) == 200u);
  assert(tlsscReplayIntervalPure(4) == 200u);
  assert(tlsscReplayIntervalPure(5) == 2000u);
  assert(tlsscReplayIntervalPure(24) == 2000u);
  assert(tlsscReplayIntervalPure(25) == 5000u);
  assert(tlsscReplayFrameFreshPure(1000u, 900u));
  assert(!tlsscReplayFrameFreshPure(1000u, 899u));
  assert(tlsscReplayWakeGapPure(1000u, 61000u));
  assert(!tlsscReplayWakeGapPure(1000u, 60999u));
  assert(tlsscReplayStockRenewPure(1000u, 3000u));
  assert(!tlsscReplayStockRenewPure(1000u, 2999u));
  assert(tlsscReplayCounterAdvancedPure(9u, 10u));
  assert(tlsscReplayCounterAdvancedPure(0xFFFFFFFFu, 0u));
  assert(!tlsscReplayCounterAdvancedPure(10u, 0u));
  assert(!tlsscReplayCounterAdvancedPure(10u, 10u));

  uint8_t payload[8] = {0x1B, 1, 2, 3, 4, 5, 6, 7};
  uint8_t packed[TLSSC_REPLAY_CACHE_BYTES_PURE] = {};
  assert(tlsscReplayCachePackPure(
      packed, TLSSC_REPLAY_BUS_CAN_B_PURE, payload, 8u));
  uint8_t bus = 0, dlc = 0, unpacked[8] = {};
  assert(tlsscReplayCacheUnpackPure(packed, bus, unpacked, dlc));
  assert(bus == TLSSC_REPLAY_BUS_CAN_B_PURE && dlc == 8u);
  assert(std::memcmp(payload, unpacked, sizeof(payload)) == 0);

  TlsscReplayStatePure state = {};
  tlsscReplayStateResetPure(state);
  assert(tlsscReplayArmPure(
      state, TLSSC_REPLAY_BUS_CAN_B_PURE, payload, 8u, 1000u));
  assert(state.state == TLSSC_REPLAY_ARMED_PURE);
  assert(state.wakes == 1u && state.cycleFrames == 0u);
  tlsscReplayBusFramePure(state, 1000u);
  sendDue(state, 1000u);
  assert(state.frames == 1u && state.cycleFrames == 1u);
  assert(!tlsscReplayTickPure(state, 1199u));
  sendDue(state, 1200u);
  sendDue(state, 1400u);
  sendDue(state, 1600u);
  sendDue(state, 1800u);
  assert(state.frames == 5u);
  assert(!tlsscReplayTickPure(state, 3799u));
  sendDue(state, 3800u);

  tlsscReplayYieldPure(state, 4000u);
  assert(state.state == TLSSC_REPLAY_YIELD_PURE);
  assert(!tlsscReplayTickPure(state, 5999u));
  sendDue(state, 6000u);

  const uint16_t cycleFramesBeforeRenew = state.cycleFrames;
  assert(tlsscReplayRenewPure(
      state, TLSSC_REPLAY_BUS_CAN_B_PURE, payload, 8u, 7000u));
  assert(state.renews == 1u && state.wakes == 1u);
  assert(state.cycleFrames == cycleFramesBeforeRenew);
  tlsscReplayBusFramePure(state, 7000u);
  sendDue(state, 7000u);

  assert(tlsscReplayArmPure(
      state, TLSSC_REPLAY_BUS_CAN_B_PURE, payload, 8u, 70000u));
  assert(state.wakes == 2u && state.renews == 1u);
  assert(state.cycleFrames == 0u);

  tlsscReplayBusFramePure(state, 70000u);
  state.frames = TLSSC_REPLAY_MAX_FRAMES_PURE;
  assert(!tlsscReplayTickPure(state, 70000u));
  assert(state.stopReason == TLSSC_REPLAY_STOP_FRAME_BUDGET_PURE);

  assert(tlsscReplayArmPure(
      state, TLSSC_REPLAY_BUS_CAN_B_PURE, payload, 8u, 80000u));
  tlsscReplayBusFramePure(state, 80000u);
  state.cycleFrames = TLSSC_REPLAY_CYCLE_MAX_FRAMES_PURE;
  assert(!tlsscReplayTickPure(state, 80000u));
  assert(state.stopReason == TLSSC_REPLAY_STOP_CYCLE_BUDGET_PURE);

  tlsscReplayFailPure(state, TLSSC_REPLAY_STOP_NO_CACHE_PURE);
  assert(state.state == TLSSC_REPLAY_DONE_PURE);
  assert(state.stopReason == TLSSC_REPLAY_STOP_NO_CACHE_PURE);

  assert(tlsscReplayGatePure(true, true));
  assert(!tlsscReplayGatePure(true, false));
  assert(!tlsscReplayGatePure(false, true));

  std::cout << "TLSSC_REPLAY_HOST_TEST_OK\n";
  return 0;
}
