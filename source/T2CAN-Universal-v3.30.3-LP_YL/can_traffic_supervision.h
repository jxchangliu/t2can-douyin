#pragma once

#include "board_profile.h"

enum class CanTrafficPhase {
  WaitForTraffic,
  BothActive,
  MonitorEstablishedSession,
  RetryColdAcquisition,
};

static constexpr bool canStartupTxHold(bool pairObserved) {
  return T2CAN_BOARD_PROFILE == T2CAN_BOARD_N16R8_MODULAR && !pairObserved;
}

// Driver and task faults are handled separately by the supervisor.
static inline CanTrafficPhase canTrafficPhase(
    bool passive, bool pairObserved, bool aFresh, bool bFresh) {
  if (passive) return CanTrafficPhase::WaitForTraffic;
  if (aFresh && bFresh) return CanTrafficPhase::BothActive;
  if (canStartupTxHold(pairObserved)) return CanTrafficPhase::WaitForTraffic;
  return pairObserved ? CanTrafficPhase::MonitorEstablishedSession
                      : CanTrafficPhase::RetryColdAcquisition;
}
