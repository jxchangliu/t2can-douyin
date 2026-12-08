#pragma once
#include <stdint.h>
#include <string.h>

static constexpr uint16_t SUMMON_RANGE_CAR_POS_ID = 0x309u;
static constexpr uint16_t SUMMON_RANGE_PHONE_POS_ID = 0x3DBu;
static constexpr uint16_t SUMMON_RANGE_GOAL_POS_ID = 0x3DCu;
static constexpr uint32_t SUMMON_RANGE_STALE_MS = 5000u;
static constexpr uint32_t SUMMON_RANGE_PERIOD_MS = 107u;
static constexpr uint32_t SUMMON_RANGE_GUARD_BEFORE_MS = 45u;
static constexpr uint32_t SUMMON_RANGE_GUARD_AFTER_MS = 35u;
static constexpr uint32_t SUMMON_RANGE_ERROR_BACKOFF_MS = 1000u;
static constexpr uint32_t SUMMON_RANGE_MIN_PERIOD_MS = 200u;
static constexpr uint32_t SUMMON_RANGE_MAX_PERIOD_MS = 15000u;

static inline bool summonRangePeriodicSafePure(
    uint32_t nowMs, uint32_t stockMs, uint32_t stockPeriodMs,
    uint32_t backoffUntilMs) {
  if (backoffUntilMs != 0u && (int32_t)(nowMs - backoffUntilMs) < 0) return false;
  if (stockMs == 0u) return false;
  const uint32_t age = (uint32_t)(nowMs - stockMs);
  if (age < 15u) return false;
  if (stockPeriodMs >= SUMMON_RANGE_MIN_PERIOD_MS &&
      stockPeriodMs <= SUMMON_RANGE_MAX_PERIOD_MS) {
    const uint32_t phase = age % stockPeriodMs;
    if (phase >= stockPeriodMs - SUMMON_RANGE_GUARD_BEFORE_MS ||
        phase <= SUMMON_RANGE_GUARD_AFTER_MS)
      return false;
  } else if (age >= 955u) {
    const uint32_t phase = age % 1000u;
    if (phase >= 955u || phase <= SUMMON_RANGE_GUARD_AFTER_MS) return false;
  }
  return true;
}

static inline bool summonRangeCoordsNonZeroPure(const uint8_t data[8]) {
  if (!data) return false;
  for (uint8_t i = 0; i < 7u; ++i) if (data[i] != 0u) return true;
  return (data[7] & 0x01u) != 0u;
}

static inline bool summonRangeApplyPure(
    const uint8_t carPos[8], const uint8_t stockPhone[8], uint8_t out[8]) {
  if (!carPos || !stockPhone || !out || !summonRangeCoordsNonZeroPure(carPos))
    return false;
  memcpy(out, carPos, 7u);
  out[7] = (uint8_t)((stockPhone[7] & 0xFEu) | (carPos[7] & 0x01u));
  return true;
}
