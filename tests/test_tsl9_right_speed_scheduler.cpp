#include <cassert>
#include <cstdint>
#include <iostream>

#include "../source/T2CAN-Universal-v3.30.3-LP_YL/tsl9_input_scheduler_pure.h"

static Tsl9InputInputsPure inputs(uint32_t now, uint32_t randomValue) {
  Tsl9InputInputsPure in = {};
  in.nowMs = now;
  in.enabled = true;
  in.warningActive = false;
  in.txAllowed = true;
  in.templateFresh = true;
  in.mode = TSL9_INPUT_MODE_LEFT_VOLUME_PURE;  // legacy NVS value
  in.randomValue = randomValue;
  in.periodicIntervalSeconds = 30u;
  in.sequencePattern = TSL9_INPUT_PATTERN_PAIR_PURE;
  in.warningEdgeOnly = true;
  return in;
}

int main() {
  assert(tsl9InputModeSanitizePure(TSL9_INPUT_MODE_LEFT_VOLUME_PURE) ==
         TSL9_INPUT_MODE_RIGHT_SPEED_PURE);
  assert(tsl9InputModeSanitizePure(0xFFu) ==
         TSL9_INPUT_MODE_RIGHT_SPEED_PURE);

  uint8_t frame[8] = {0x01u, 0u, 0x15u, 0u, 0u, 0u, 0x10u, 0u};
  const Tsl9InputCommandPure legacyUp = {
      TSL9_INPUT_COMMAND_STEP_PURE, TSL9_INPUT_MODE_LEFT_VOLUME_PURE,
      0u, 1, 1};
  tsl9InputApplyCommandPure(legacyUp, frame);
  assert((frame[2] & 0x3Fu) == 0x15u);  // left volume is untouched
  assert((frame[3] & 0x3Fu) == 0x01u);  // right speed receives the tick
  assert(frame[6] == 0x10u);            // right-button QF is preserved

  for (uint32_t r = 0u; r < 1000u; ++r) {
    const uint32_t interval = tsl9InputRandomPeriodicMsPure(30u, r);
    assert(interval >= 12000u && interval <= 18000u);
    const uint32_t gap = tsl9InputStepDelayMsPure(
        TSL9_INPUT_PATTERN_PAIR_PURE, 0u, r);
    assert(gap >= TSL9_INPUT_PAIR_GAP_MIN_MS_PURE);
    assert(gap <= TSL9_INPUT_PAIR_GAP_MAX_MS_PURE);
  }
  assert(tsl9InputRandomPeriodicMsPure(1u, 7u) >= 8000u);

  Tsl9InputSchedulerPure scheduler;
  Tsl9InputInputsPure in = inputs(1000u, 13u);
  Tsl9InputCommandPure command = scheduler.service(in);
  assert(command.kind == TSL9_INPUT_COMMAND_NONE_PURE);
  Tsl9InputSnapshotPure snap = scheduler.snapshot(1000u);
  assert(snap.nextActionInMs >= 12000u && snap.nextActionInMs <= 18000u);

  in.nowMs += snap.nextActionInMs;
  command = scheduler.service(in);
  assert(command.kind == TSL9_INPUT_COMMAND_STEP_PURE);
  assert(command.mode == TSL9_INPUT_MODE_RIGHT_SPEED_PURE);
  assert(command.leftTick == 0 && command.rightTick == 1);
  const uint32_t upMs = in.nowMs;
  (void)scheduler.onCommandResult(command, true, upMs, 5u);

  in.nowMs = upMs + TSL9_INPUT_PAIR_GAP_MIN_MS_PURE - 1u;
  assert(scheduler.service(in).kind == TSL9_INPUT_COMMAND_NONE_PURE);
  in.nowMs = upMs + TSL9_INPUT_PAIR_GAP_MAX_MS_PURE;
  command = scheduler.service(in);
  assert(command.kind == TSL9_INPUT_COMMAND_STEP_PURE);
  assert(command.leftTick == 0 && command.rightTick == -1);
  (void)scheduler.onCommandResult(command, true, in.nowMs, 29u);
  snap = scheduler.snapshot(in.nowMs);
  assert(!snap.active && snap.successCount == 1u);
  assert(snap.nextActionInMs >= 12000u && snap.nextActionInMs <= 18000u);

  // A failed balancing DOWN is retried, never replaced by another UP.
  Tsl9InputSchedulerPure retryScheduler;
  in = inputs(5000u, 2u);
  in.warningActive = true;
  command = retryScheduler.service(in);
  assert(command.rightTick == 1);
  (void)retryScheduler.onCommandResult(command, true, in.nowMs, 0u);
  in.nowMs += TSL9_INPUT_PAIR_GAP_MAX_MS_PURE;
  command = retryScheduler.service(in);
  assert(command.rightTick == -1);
  (void)retryScheduler.onCommandResult(command, false, in.nowMs, 0u);
  snap = retryScheduler.snapshot(in.nowMs);
  assert(snap.active && snap.retryPending);
  in.nowMs += TSL9_INPUT_BALANCE_RETRY_MS_PURE - 1u;
  assert(retryScheduler.service(in).kind == TSL9_INPUT_COMMAND_NONE_PURE);
  in.nowMs += 1u;
  command = retryScheduler.service(in);
  assert(command.kind == TSL9_INPUT_COMMAND_STEP_PURE);
  assert(command.rightTick == -1);
  (void)retryScheduler.onCommandResult(command, true, in.nowMs, 31u);
  snap = retryScheduler.snapshot(in.nowMs);
  assert(!snap.active && snap.successCount == 1u);
  // The same warning remains active, but edge-only policy returns to the long
  // randomized period instead of repeating every 2-3 seconds.
  assert(snap.nextActionInMs >= 12000u && snap.nextActionInMs <= 18000u);

  std::cout << "TSL9_RIGHT_SPEED_SCHEDULER_OK\n";
  return 0;
}
