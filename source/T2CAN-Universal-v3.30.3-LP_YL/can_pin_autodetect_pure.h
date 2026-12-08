#pragma once
#include <stdint.h>

enum CanPinDirectionPure : uint8_t {
  CAN_PIN_DIRECTION_UNKNOWN_PURE = 0u,
  CAN_PIN_DIRECTION_NORMAL_PURE = 1u,   // TX7 / RX6
  CAN_PIN_DIRECTION_SWAPPED_PURE = 2u,  // TX6 / RX7
};

enum CanPinDetectPhasePure : uint8_t {
  CAN_PIN_PHASE_FIXED_PURE = 0u,
  CAN_PIN_PHASE_VERIFY_PREFERRED_PURE = 1u,
  CAN_PIN_PHASE_QUALIFY_ALTERNATE_PURE = 2u,
  CAN_PIN_PHASE_VERIFY_ALTERNATE_PURE = 3u,
  CAN_PIN_PHASE_CONFIRMED_PURE = 4u,
  CAN_PIN_PHASE_WAITING_SILENT_PURE = 5u,
  CAN_PIN_PHASE_MAINTENANCE_PURE = 6u,
  CAN_PIN_PHASE_ERROR_PURE = 7u,
};

enum CanPinDetectDecisionPure : uint8_t {
  CAN_PIN_DECISION_WAIT_PURE = 0u,
  CAN_PIN_DECISION_CONFIRM_PREFERRED_PURE = 1u,
  CAN_PIN_DECISION_VERIFY_ALTERNATE_PURE = 2u,
  CAN_PIN_DECISION_CONFIRM_ALTERNATE_PURE = 3u,
  CAN_PIN_DECISION_RETRY_PREFERRED_PURE = 4u,
};

static constexpr uint16_t CAN_PIN_CONFIRM_VALID_FRAMES_PURE = 64u;
static constexpr uint8_t CAN_PIN_CONFIRM_DISTINCT_IDS_PURE = 3u;
static constexpr uint32_t CAN_PIN_ALTERNATE_ACTIVITY_MS_PURE = 10000u;
static constexpr uint32_t CAN_PIN_ALTERNATE_VERIFY_MS_PURE = 2000u;
static constexpr uint32_t CAN_PIN_ACTIVITY_WINDOW_MS_PURE = 250u;
static constexpr uint16_t CAN_PIN_ACTIVITY_MIN_EDGES_PURE = 16u;
static constexpr uint32_t CAN_PIN_VALID_BURST_GAP_MS_PURE = 250u;

static constexpr uint32_t CAN_PIN_RECORD_MAGIC_PURE = 0x43500100u;

static inline bool canPinDirectionValidPure(uint8_t direction) {
  return direction == CAN_PIN_DIRECTION_NORMAL_PURE ||
         direction == CAN_PIN_DIRECTION_SWAPPED_PURE;
}

static inline uint8_t canPinOppositeDirectionPure(uint8_t direction) {
  return direction == CAN_PIN_DIRECTION_SWAPPED_PURE
      ? CAN_PIN_DIRECTION_NORMAL_PURE
      : CAN_PIN_DIRECTION_SWAPPED_PURE;
}

static inline int8_t canPinTxForDirectionPure(uint8_t direction) {
  return direction == CAN_PIN_DIRECTION_SWAPPED_PURE ? 6 : 7;
}

static inline int8_t canPinRxForDirectionPure(uint8_t direction) {
  return direction == CAN_PIN_DIRECTION_SWAPPED_PURE ? 7 : 6;
}

static inline uint32_t canPinEncodeRecordPure(uint8_t direction) {
  return canPinDirectionValidPure(direction)
      ? (CAN_PIN_RECORD_MAGIC_PURE | direction)
      : 0u;
}

static inline uint8_t canPinDecodeRecordPure(uint32_t record) {
  if ((record & 0xFFFFFF00u) != CAN_PIN_RECORD_MAGIC_PURE)
    return CAN_PIN_DIRECTION_UNKNOWN_PURE;
  const uint8_t direction = (uint8_t)(record & 0xFFu);
  return canPinDirectionValidPure(direction)
      ? direction : CAN_PIN_DIRECTION_UNKNOWN_PURE;
}

static inline bool canPinFramesConfirmedPure(
    uint32_t burstValidFrames, uint8_t distinctIds) {
  return burstValidFrames >= CAN_PIN_CONFIRM_VALID_FRAMES_PURE &&
         distinctIds >= CAN_PIN_CONFIRM_DISTINCT_IDS_PURE;
}

static inline CanPinDetectDecisionPure canPinPreferredDecisionPure(
    uint32_t totalValidFrames, uint32_t burstValidFrames,
    uint8_t distinctIds, uint32_t alternateActiveMs) {
  if (canPinFramesConfirmedPure(burstValidFrames, distinctIds))
    return CAN_PIN_DECISION_CONFIRM_PREFERRED_PURE;
  if (totalValidFrames == 0u &&
      alternateActiveMs >= CAN_PIN_ALTERNATE_ACTIVITY_MS_PURE)
    return CAN_PIN_DECISION_VERIFY_ALTERNATE_PURE;
  return CAN_PIN_DECISION_WAIT_PURE;
}

static inline CanPinDetectDecisionPure canPinAlternateDecisionPure(
    uint32_t elapsedMs, uint32_t burstValidFrames, uint8_t distinctIds) {
  if (elapsedMs < CAN_PIN_ALTERNATE_VERIFY_MS_PURE)
    return CAN_PIN_DECISION_WAIT_PURE;
  return canPinFramesConfirmedPure(burstValidFrames, distinctIds)
      ? CAN_PIN_DECISION_CONFIRM_ALTERNATE_PURE
      : CAN_PIN_DECISION_RETRY_PREFERRED_PURE;
}

