#pragma once
#include <stdint.h>

static constexpr uint8_t BOOT_GUARD_LIMIT_PURE = 3u;

static inline uint8_t bootGuardNextStreakPure(
    uint8_t previous, bool powerCycle, bool expectedRestart,
    bool previousBootStable, bool unexpectedReason) {
  if (powerCycle || expectedRestart || previousBootStable || !unexpectedReason)
    return 0u;
  return previous == 0xFFu ? previous : (uint8_t)(previous + 1u);
}

static inline bool bootGuardSafeModePure(uint8_t streak) {
  return streak >= BOOT_GUARD_LIMIT_PURE;
}
