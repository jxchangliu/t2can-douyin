#include <cassert>

#include "../source/T2CAN-Universal-v3.30.3-LP_YL/can_traffic_supervision.h"

int main() {
  const bool modular = T2CAN_BOARD_PROFILE == T2CAN_BOARD_N16R8_MODULAR;
  const CanTrafficPhase cold = modular ? CanTrafficPhase::WaitForTraffic
                                       : CanTrafficPhase::RetryColdAcquisition;

  assert(canStartupTxHold(false) == modular);
  assert(canTrafficPhase(false, false, false, false) == cold);
  assert(canTrafficPhase(false, false, true, false) == cold);
  assert(canTrafficPhase(false, false, false, true) == cold);
  assert(canTrafficPhase(false, false, true, true) == CanTrafficPhase::BothActive);

  assert(!canStartupTxHold(true));
  assert(canTrafficPhase(false, true, true, false) == CanTrafficPhase::MonitorEstablishedSession);
  assert(canTrafficPhase(false, true, false, true) == CanTrafficPhase::MonitorEstablishedSession);
  assert(canTrafficPhase(false, true, false, false) == CanTrafficPhase::MonitorEstablishedSession);
  assert(canTrafficPhase(false, true, true, true) == CanTrafficPhase::BothActive);

  assert(canTrafficPhase(true, false, true, true) == CanTrafficPhase::WaitForTraffic);
  assert(canTrafficPhase(true, true, true, false) == CanTrafficPhase::WaitForTraffic);
}
