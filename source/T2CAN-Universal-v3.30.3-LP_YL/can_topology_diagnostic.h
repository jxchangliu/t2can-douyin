#pragma once
#include <stdint.h>

// Passive CAN wiring diagnosis. The detector observes already-received standard
// data frames only; it never transmits a probe frame or changes feature gates.
enum CanTopologyVerdictCodePure : uint8_t {
  CAN_TOPOLOGY_INSUFFICIENT_DATA_PURE = 0,
  CAN_TOPOLOGY_NORMAL_PURE = 1,
  CAN_TOPOLOGY_CHANNELS_SWAPPED_PURE = 2,
  CAN_TOPOLOGY_CAN_A_MISSING_PURE = 3,
  CAN_TOPOLOGY_CAN_B_MISSING_PURE = 4,
  CAN_TOPOLOGY_NO_TRAFFIC_PURE = 5,
  CAN_TOPOLOGY_PHYSICAL_ERROR_PURE = 6,
  CAN_TOPOLOGY_OVERLOAD_PURE = 7,
  CAN_TOPOLOGY_WRONG_OR_MIXED_PURE = 8,
  CAN_TOPOLOGY_STALE_PURE = 9,
  CAN_TOPOLOGY_UNSUPPORTED_PURE = 10
};

static constexpr uint32_t CAN_TOPOLOGY_OBSERVE_MS_PURE = 8000u;
static constexpr uint32_t CAN_TOPOLOGY_MIN_SIGNATURE_HITS_PURE = 6u;
static constexpr uint8_t CAN_TOPOLOGY_MIN_DISTINCT_IDS_PURE = 2u;

struct CanTopologySignaturePure {
  uint8_t expectedBus; // 1=physical CAN A, 2=physical CAN B, 0=not a signature
  uint8_t bit;
};

static inline uint8_t canTopologySignatureBitPure(uint16_t id) {
  switch (id) {
    case 0x082u: return 0u;
    case 0x102u: return 1u;
    case 0x118u: return 2u;
    case 0x186u: return 3u;
    case 0x249u: return 4u;
    case 0x24Au: return 5u;
    case 0x331u: return 6u;
    case 0x334u: return 7u;
    case 0x370u: return 8u;
    case 0x399u: return 9u;
    case 0x3C2u: return 10u;
    case 0x3E9u: return 11u;
    case 0x3F8u: return 12u;
    case 0x3FDu: return 13u;
    default: return 0xFFu;
  }
}

static inline CanTopologySignaturePure canTopologySignatureForFramePure(
    bool ylPartyVh, uint16_t id, uint8_t dlc) {
  CanTopologySignaturePure out = {};
  if (dlc < 3u) return out;
  const uint8_t bit = canTopologySignatureBitPure(id);
  if (bit == 0xFFu) return out;
  out.bit = bit;
  if (ylPartyVh) {
    // YL VH also carries a short 0x24A frame. Only the DLC 8 Party form is a
    // safe role signature; the DLC 4 form must not be counted as swapped.
    if (id == 0x24Au && dlc < 8u) return {};
    switch (id) {
      case 0x24Au: case 0x331u: case 0x370u: case 0x399u:
        out.expectedBus = 1u; // Party / physical CAN A
        break;
      case 0x082u: case 0x102u: case 0x249u: case 0x334u:
      case 0x3C2u: case 0x3F8u: case 0x3FDu:
        out.expectedBus = 2u; // VH / physical CAN B
        break;
      default:
        break;
    }
  } else {
    switch (id) {
      case 0x082u: case 0x102u: case 0x249u: case 0x334u:
      case 0x3C2u: case 0x3E9u:
        out.expectedBus = 1u; // Body / physical CAN A
        break;
      case 0x118u: case 0x186u: case 0x24Au: case 0x331u:
      case 0x399u: case 0x3F8u: case 0x3FDu:
        out.expectedBus = 2u; // Chassis / physical CAN B
        break;
      default:
        break;
    }
  }
  return out;
}

static inline uint8_t canTopologyPopcount16Pure(uint16_t value) {
  uint8_t count = 0;
  while (value) {
    count = (uint8_t)(count + (value & 1u));
    value >>= 1u;
  }
  return count;
}

struct CanTopologyBusEvidencePure {
  uint32_t expectedHits;
  uint32_t unexpectedHits;
  uint16_t expectedMask;
  uint16_t unexpectedMask;
  uint32_t lastExpectedMs;
  uint32_t lastUnexpectedMs;
};

struct CanTopologyDiagnosticSnapshotPure {
  CanTopologyBusEvidencePure canA;
  CanTopologyBusEvidencePure canB;
  uint32_t startedMs;
  uint32_t mcpOverflowBaseline;
  uint32_t mcpBusOffBaseline;
  uint32_t twaiBusOffBaseline;
  uint32_t twaiBusErrorBaseline;
  uint32_t twaiRxMissedBaseline;
  uint32_t twaiRxOverrunBaseline;
};

struct CanTopologyVerdictInputPure {
  bool supported;
  bool canASeen;
  bool canBSeen;
  bool canAOnline;
  bool canBOnline;
  bool physicalError;
  bool overload;
  uint32_t elapsedMs;
  uint32_t canAExpectedHits;
  uint32_t canAUnexpectedHits;
  uint32_t canBExpectedHits;
  uint32_t canBUnexpectedHits;
  uint8_t canAExpectedDistinct;
  uint8_t canAUnexpectedDistinct;
  uint8_t canBExpectedDistinct;
  uint8_t canBUnexpectedDistinct;
};

static inline bool canTopologyEvidenceConfirmedPure(uint32_t hits,
                                                     uint8_t distinct) {
  return hits >= CAN_TOPOLOGY_MIN_SIGNATURE_HITS_PURE &&
         distinct >= CAN_TOPOLOGY_MIN_DISTINCT_IDS_PURE;
}

static inline CanTopologyVerdictCodePure canTopologyVerdictPure(
    const CanTopologyVerdictInputPure &in) {
  if (!in.supported) return CAN_TOPOLOGY_UNSUPPORTED_PURE;
  if (in.physicalError) return CAN_TOPOLOGY_PHYSICAL_ERROR_PURE;
  if (in.elapsedMs < CAN_TOPOLOGY_OBSERVE_MS_PURE)
    return CAN_TOPOLOGY_INSUFFICIENT_DATA_PURE;
  if (!in.canASeen && !in.canBSeen) return CAN_TOPOLOGY_NO_TRAFFIC_PURE;
  if (!in.canASeen) return CAN_TOPOLOGY_CAN_A_MISSING_PURE;
  if (!in.canBSeen) return CAN_TOPOLOGY_CAN_B_MISSING_PURE;

  const bool aExpected = canTopologyEvidenceConfirmedPure(
      in.canAExpectedHits, in.canAExpectedDistinct);
  const bool bExpected = canTopologyEvidenceConfirmedPure(
      in.canBExpectedHits, in.canBExpectedDistinct);
  const bool aUnexpected = canTopologyEvidenceConfirmedPure(
      in.canAUnexpectedHits, in.canAUnexpectedDistinct);
  const bool bUnexpected = canTopologyEvidenceConfirmedPure(
      in.canBUnexpectedHits, in.canBUnexpectedDistinct);

  if (aUnexpected && bUnexpected && !aExpected && !bExpected)
    return CAN_TOPOLOGY_CHANNELS_SWAPPED_PURE;
  if (aUnexpected || bUnexpected)
    return CAN_TOPOLOGY_WRONG_OR_MIXED_PURE;
  if (in.overload) return CAN_TOPOLOGY_OVERLOAD_PURE;
  if (aExpected && bExpected)
    return in.canAOnline && in.canBOnline
        ? CAN_TOPOLOGY_NORMAL_PURE : CAN_TOPOLOGY_STALE_PURE;
  return CAN_TOPOLOGY_INSUFFICIENT_DATA_PURE;
}

static inline const char *canTopologyVerdictNamePure(
    CanTopologyVerdictCodePure code) {
  switch (code) {
    case CAN_TOPOLOGY_NORMAL_PURE: return "NORMAL";
    case CAN_TOPOLOGY_CHANNELS_SWAPPED_PURE: return "CHANNELS_SWAPPED_SUSPECTED";
    case CAN_TOPOLOGY_CAN_A_MISSING_PURE: return "CAN_A_MISSING";
    case CAN_TOPOLOGY_CAN_B_MISSING_PURE: return "CAN_B_MISSING";
    case CAN_TOPOLOGY_NO_TRAFFIC_PURE: return "NO_TRAFFIC";
    case CAN_TOPOLOGY_PHYSICAL_ERROR_PURE: return "PHYSICAL_ERROR";
    case CAN_TOPOLOGY_OVERLOAD_PURE: return "OVERLOAD";
    case CAN_TOPOLOGY_WRONG_OR_MIXED_PURE: return "WRONG_OR_MIXED_BUS";
    case CAN_TOPOLOGY_STALE_PURE: return "STALE";
    case CAN_TOPOLOGY_UNSUPPORTED_PURE: return "UNSUPPORTED";
    default: return "INSUFFICIENT_DATA";
  }
}

#ifdef ARDUINO
static portMUX_TYPE canTopologyDiagnosticMux = portMUX_INITIALIZER_UNLOCKED;
static CanTopologyDiagnosticSnapshotPure canTopologyDiagnosticState = {};

static void canTopologyDiagnosticReset(uint32_t now,
                                       uint32_t mcpOverflow,
                                       uint32_t mcpBusOff,
                                       uint32_t twaiBusOff,
                                       uint32_t twaiBusError,
                                       uint32_t twaiRxMissed,
                                       uint32_t twaiRxOverrun) {
  portENTER_CRITICAL(&canTopologyDiagnosticMux);
  canTopologyDiagnosticState = {};
  canTopologyDiagnosticState.startedMs = now;
  canTopologyDiagnosticState.mcpOverflowBaseline = mcpOverflow;
  canTopologyDiagnosticState.mcpBusOffBaseline = mcpBusOff;
  canTopologyDiagnosticState.twaiBusOffBaseline = twaiBusOff;
  canTopologyDiagnosticState.twaiBusErrorBaseline = twaiBusError;
  canTopologyDiagnosticState.twaiRxMissedBaseline = twaiRxMissed;
  canTopologyDiagnosticState.twaiRxOverrunBaseline = twaiRxOverrun;
  portEXIT_CRITICAL(&canTopologyDiagnosticMux);
}

static void canTopologyDiagnosticObserve(bool ylPartyVh, uint8_t physicalBus,
                                         uint16_t id, uint8_t dlc,
                                         uint32_t now) {
  const CanTopologySignaturePure sig =
      canTopologySignatureForFramePure(ylPartyVh, id, dlc);
  if (sig.expectedBus == 0u || physicalBus > 1u) return;
  const uint16_t bit = (uint16_t)(1u << sig.bit);
  portENTER_CRITICAL(&canTopologyDiagnosticMux);
  if (canTopologyDiagnosticState.startedMs == 0u)
    canTopologyDiagnosticState.startedMs = now;
  CanTopologyBusEvidencePure &bus = physicalBus == 0u
      ? canTopologyDiagnosticState.canA : canTopologyDiagnosticState.canB;
  if (sig.expectedBus == (uint8_t)(physicalBus + 1u)) {
    bus.expectedHits++;
    bus.expectedMask |= bit;
    bus.lastExpectedMs = now;
  } else {
    bus.unexpectedHits++;
    bus.unexpectedMask |= bit;
    bus.lastUnexpectedMs = now;
  }
  portEXIT_CRITICAL(&canTopologyDiagnosticMux);
}

static CanTopologyDiagnosticSnapshotPure canTopologyDiagnosticSnapshot() {
  CanTopologyDiagnosticSnapshotPure out = {};
  portENTER_CRITICAL(&canTopologyDiagnosticMux);
  out = canTopologyDiagnosticState;
  portEXIT_CRITICAL(&canTopologyDiagnosticMux);
  return out;
}
#endif
