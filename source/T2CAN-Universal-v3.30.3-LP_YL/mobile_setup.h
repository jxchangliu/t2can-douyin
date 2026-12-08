#pragma once
// This GATT service is deliberately a typed profile editor, not an HTTP proxy.
// All persistence and profile transitions execute on the existing web owner task.
namespace MobileSetup {
constexpr char serviceID[] = "f9c30001-4a7b-4d4f-a6a7-544548414f57";
constexpr char infoID[] = "f9c30005-4a7b-4d4f-a6a7-544548414f57";
constexpr char editID[] = "f9c30006-4a7b-4d4f-a6a7-544548414f57";
constexpr size_t publicSize = 65, challengeSize = 16, prefixSize = 7 + challengeSize + publicSize;
constexpr size_t legacyLength = prefixSize + 64, credentialSize = 32;
constexpr size_t maxMessageLength = 4 + 16 + 65 + 32 + 1 + 63 + 64;
struct Request { uint16_t length; uint8_t bytes[maxMessageLength]; };
// One atomic NVS record reserves ownership together with the pending profile.
// On power loss the boot path finishes the existing profile save before CAN starts.
struct Journal { uint8_t version, pending, profile, topology, turn, owner[publicSize]; };
static_assert(sizeof(Journal) == 70 && legacyLength == 152, "BLE setup wire layout");
enum Result : uint8_t { none, accepted, otherOwner, badSignature, unsupportedModel, parkRequired,
                       storageError, maintenanceBusy, staleRequest, alreadyConfigured, invalidPassword, hotspotError };
static Journal saved{};
static bool owned = false;
static uint8_t status[68] = {'T','H','S','1'};
static portMUX_TYPE infoLock = portMUX_INITIALIZER_UNLOCKED;
static QueueHandle_t queue = nullptr;
static uint32_t restartAt = 0;

static bool validProfile(uint8_t model, uint8_t topology, uint8_t turn) {
  return vehicleProfileValid(model) && vehicleProfileTurnValid(model, topology, turn);
}
static bool saveJournal(const Journal &value) {
  if (!nvsCheckedWriteBlob("thw_setup", "owner", &value, sizeof(value))) return false;
  saved = value;
  owned = true;
  return true;
}
static bool finishPending() {
  if (!vehicleProfileSave(saved.profile, saved.topology, saved.turn)) return false;
  Journal complete = saved;
  complete.pending = 0;
  return saveJournal(complete);
}
static bool loadAtBoot(bool recoveryMode) {
  if (!nvsCheckedReadBlob("thw_setup", "owner", &saved, sizeof(saved), owned)) return false;
  if (!owned) return true;
  if (saved.version != 1 || saved.pending > 1 || saved.owner[0] != 4 ||
      !validProfile(saved.profile, saved.topology, saved.turn)) return false;
  return !saved.pending || (!recoveryMode && finishPending());
}

static bool verifySigned(const uint8_t *b, size_t signedSize, size_t keyOffset) {
  uint8_t hash[32];
  if (mbedtls_sha256(b, signedSize, hash, 0) != 0) return false;
  mbedtls_ecp_group group;
  mbedtls_ecp_point point;
  mbedtls_mpi r, s;
  mbedtls_ecp_group_init(&group); mbedtls_ecp_point_init(&point);
  mbedtls_mpi_init(&r); mbedtls_mpi_init(&s);
  const bool ok = b[keyOffset] == 4 && mbedtls_ecp_group_load(&group, MBEDTLS_ECP_DP_SECP256R1) == 0 &&
      mbedtls_ecp_point_read_binary(&group, &point, b + keyOffset, publicSize) == 0 &&
      mbedtls_ecp_check_pubkey(&group, &point) == 0 &&
      mbedtls_mpi_read_binary(&r, b + signedSize, 32) == 0 &&
      mbedtls_mpi_read_binary(&s, b + signedSize + 32, 32) == 0 &&
      mbedtls_ecdsa_verify(&group, hash, sizeof(hash), &point, &r, &s) == 0;
  mbedtls_mpi_free(&r); mbedtls_mpi_free(&s);
  mbedtls_ecp_point_free(&point); mbedtls_ecp_group_free(&group);
  return ok;
}
// A guest ticket is minted only by a request received on this module's SoftAP.
// It is bound to both public keys. No roster eviction or owner replacement is needed.
static uint8_t ticketKey[32];
static bool ticketKeyReady = false;
static bool makeTicket(const uint8_t *publicKey, uint8_t *out, bool create) {
  if (!owned) return false;
  if (!ticketKeyReady) {
    bool found = false;
    if (!nvsCheckedReadBlob("thw_setup", "wifi_issuer", ticketKey, sizeof(ticketKey), found)) return false;
    if (!found) {
      if (!create) return false;
      esp_fill_random(ticketKey, sizeof(ticketKey));
      if (!nvsCheckedWriteBlob("thw_setup", "wifi_issuer", ticketKey, sizeof(ticketKey))) return false;
    }
    ticketKeyReady = true;
  }
  uint8_t material[4 + 2 * publicSize]; memcpy(material, "THG1", 4);
  memcpy(material + 4, saved.owner, publicSize); memcpy(material + 4 + publicSize, publicKey, publicSize);
  const auto *md = mbedtls_md_info_from_type(MBEDTLS_MD_SHA256);
  return md && mbedtls_md_hmac(md, ticketKey, sizeof(ticketKey), material, sizeof(material), out) == 0;
}
static bool authorized(const uint8_t *key, const uint8_t *ticket) {
  if (!owned) return false;
  if (memcmp(saved.owner, key, publicSize) == 0) return true;
  uint8_t expected[credentialSize];
  return ticket && makeTicket(key, expected, false) && mbedtls_ct_memcmp(expected, ticket, credentialSize) == 0;
}
static bool validPassword(const uint8_t *bytes, size_t size) {
  if (size < 8 || size > 63) return false;
  for (size_t i = 0; i < size; ++i) if (bytes[i] < 32 || bytes[i] == 127) return false;
  return true;
}
static void publish(Result result, const uint8_t *receipt) {
  uint8_t nonce[16], fingerprint[32] = {};
  esp_fill_random(nonce, sizeof(nonce));
  if (owned) mbedtls_sha256(saved.owner, sizeof(saved.owner), fingerprint, 0);
  uint8_t flags = (owned ? 1 : 0) | (vehicleProfileSetupMode ? 2 : 0) |
                  ((vehicleProfileNvsError || bootLoopSafeMode) ? 4 : 0) | (saved.pending ? 8 : 0);
  portENTER_CRITICAL(&infoLock);
  status[4] = flags; status[5] = T2CAN_BOARD_PROFILE;
  status[6] = activeVehicleProfile; status[7] = activeVehicleTopology; status[8] = activeTurnSignalVariant;
  status[9] = 0;
  for (uint8_t i = 1; i < 8; ++i) if (vehicleProfileValid(i)) status[9] |= 1u << i;
  status[10] = result; status[11] = 1; // Wi-Fi enrollment and signed hotspot administration
  memcpy(status + 12, nonce, 16); memcpy(status + 28, fingerprint, 16);
  if (receipt) memcpy(status + 52, receipt, 16);
  portEXIT_CRITICAL(&infoLock);
}
class InfoCallbacks final : public BLECharacteristicCallbacks {
  void onRead(BLECharacteristic *ch) override {
    uint8_t copy[sizeof(status) + sizeof(FW_VERSION) - 1];
    portENTER_CRITICAL(&infoLock); memcpy(copy, status, sizeof(status)); portEXIT_CRITICAL(&infoLock);
    memcpy(copy + sizeof(status), FW_VERSION, sizeof(FW_VERSION) - 1);
    ch->setValue(copy, sizeof(copy));
  }
};
class EditCallbacks final : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *ch) override {
    const String value = ch->getValue();
    if (!queue || value.length() < 4 || value.length() > maxMessageLength) return;
    Request request{}; request.length = value.length(); memcpy(request.bytes, value.c_str(), request.length);
    xQueueSend(queue, &request, 0);
  }
};
class PhoneServerCallbacks final : public BLEServerCallbacks {
  void onConnect(BLEServer *server) override {
    // The NimBLE library counts this connection after invoking the callback.
    if (server->getConnectedCount() + 1 < CONFIG_BT_NIMBLE_MAX_CONNECTIONS) BLEDevice::startAdvertising();
  }
};
static void start() {
  static InfoCallbacks infoCallbacks;
  static EditCallbacks editCallbacks;
  char name[24]; snprintf(name, sizeof(name), "TeHaoWu-%04X", unsigned(ESP.getEfuseMac() & 0xffff));
  queue = xQueueCreate(2, sizeof(Request));
  if (!queue || !BLEDevice::init(name)) return;
  BLEDevice::setMTU(247);
  BLESecurity::setCapability(ESP_IO_CAP_NONE);
  BLESecurity::setAuthenticationMode(ESP_LE_AUTH_REQ_SC_BOND);
  BLEServer *server = BLEDevice::createServer();
  if (!server) return;
  static PhoneServerCallbacks connections;
  server->setCallbacks(&connections);
  server->advertiseOnDisconnect(true);
  BLEService *service = server->createService(serviceID);
  if (!service) return;
  BLECharacteristic *info = service->createCharacteristic(infoID, BLECharacteristic::PROPERTY_READ);
  BLECharacteristic *edit = service->createCharacteristic(editID, BLECharacteristic::PROPERTY_WRITE | BLECharacteristic::PROPERTY_WRITE_ENC);
  if (!info || !edit) return;
  esp_fill_random(status + 44, 8);
  publish(none, nullptr);
  info->setCallbacks(&infoCallbacks); edit->setCallbacks(&editCallbacks);
  if (!service->start()) return;
  BLEAdvertising *adv = BLEDevice::getAdvertising();
  if (!adv) return;
  BLEAdvertisementData advertisement, scanResponse;
  advertisement.setFlags(0x06); advertisement.setCompleteServices(BLEUUID(serviceID));
  scanResponse.setName(name);
  adv->setAdvertisementData(advertisement); adv->setScanResponseData(scanResponse);
  if (adv->start()) T2CAN_SERIAL_PRINTF("Mobile profile BLE ready: %s\n", name);
}
static Result apply(const Request &req, bool &reboot) {
  const uint8_t *b = req.bytes;
  if (vehicleProfileNvsError || bootLoopSafeMode || saved.pending) return storageError;
  const bool guestFrame = req.length == legacyLength + credentialSize && memcmp(b, "THP2", 4) == 0;
  const bool primaryFrame = req.length == legacyLength && memcmp(b, "THP1", 4) == 0;
  if (!guestFrame && !primaryFrame) return badSignature;
  if ((owned || guestFrame) && !authorized(b + 23, guestFrame ? b + prefixSize : nullptr)) return otherOwner;
  if (!validProfile(b[4], b[5], b[6])) return unsupportedModel;
  if (!verifySigned(b, req.length - 64, 23)) return badSignature;
  const bool same = !vehicleProfileSetupMode && activeVehicleProfile == b[4] && activeVehicleTopology == b[5] && activeTurnSignalVariant == b[6];
  if (same && owned) return accepted;
  // Existing profiles can be adopted in place, but never changed by first contact.
  if (!vehicleProfileSetupMode && !owned && !same) return alreadyConfigured;
  if (!vehicleProfileSetupMode && !same) {
    uint8_t gear = 0;
    portENTER_CRITICAL(&stateMux);
    const bool parked = r79FreshGearRawLocked(millis(), gear) && gear == TESLA_GEAR_P && !gateSummoning;
    portEXIT_CRITICAL(&stateMux);
    if (!parked) return parkRequired;
  }
  if (!same && !prepareCanForMaintenance()) return maintenanceBusy;
  Journal next{1, uint8_t(!same), b[4], b[5], b[6], {}};
  memcpy(next.owner, owned ? saved.owner : b + 23, publicSize);
  if (!saveJournal(next)) return storageError;
  if (same) return accepted;
  setCanTxAdministrativeHold(true);
  if (!vehicleProfileSetupMode) invalidateCanTxStateForFullRecovery();
  // Keep the gate closed if storage fails; finishPending is retried before CAN on boot.
  if (!finishPending()) { vehicleProfileNvsError = true; return storageError; }
  reboot = true;
  return accepted;
}
// Enrollment proof = domain, current primary tag, boot ID, single-use challenge,
// guest public key and its P-256 signature. Receipt/ticket never goes in a URL.
constexpr size_t enrollLength = 4 + 16 + 8 + challengeSize + publicSize + 64;
static Result enrollOnHotspot(const uint8_t *b, size_t n, uint8_t *ticket) {
  if (!owned || vehicleProfileNvsError || bootLoopSafeMode || saved.pending || restartAt) return storageError;
  if (n != enrollLength || memcmp(b, "THA1", 4) || memcmp(b + 4, status + 28, 16) ||
      memcmp(b + 20, status + 44, 8) || memcmp(b + 28, status + 12, 16)) return staleRequest;
  if (!verifySigned(b, n - 64, 44)) return badSignature;
  if (!makeTicket(b + 44, ticket, true)) return storageError;
  publish(accepted, b + 28);
  return accepted;
}
static Result adminAction(const Request &req, bool changePassword, bool perform=true) {
  const uint8_t *b = req.bytes;
  constexpr size_t base = 4 + challengeSize + publicSize + credentialSize;
  if (req.length < base + 64 || !owned || saved.pending || vehicleProfileNvsError || bootLoopSafeMode) return storageError;
  if (changePassword) {
    if (req.length <= base + 64 || req.length != base + 1 + b[base] + 64 || !validPassword(b + base + 1, b[base])) return invalidPassword;
  } else if (req.length != base + 64) return badSignature;
  if (!authorized(b + 20, b + 20 + publicSize)) return otherOwner;
  if (!verifySigned(b, req.length - 64, 20)) return badSignature;
  if (changePassword && perform && !mobileSetHotspotPassword(b + base + 1, b[base])) return hotspotError;
  return accepted;
}
static void poll() {
  if (restartAt) {
    if (int32_t(millis() - restartAt) >= 0) { bootGuardMarkExpectedRestart(); restartT2CanSafely(); }
    return;
  }
  Request req;
  if (!queue || xQueueReceive(queue, &req, 0) != pdTRUE) return;
  const bool profile = req.length >= legacyLength && (!memcmp(req.bytes, "THP1", 4) || !memcmp(req.bytes, "THP2", 4));
  const bool check = req.length >= 20 && !memcmp(req.bytes, "THV1", 4);
  const bool change = req.length >= 20 && !memcmp(req.bytes, "THW1", 4);
  if (!profile && !check && !change) return;
  const uint8_t *nonce = req.bytes + (profile ? 7 : 4);
  if (memcmp(nonce, status + 12, challengeSize) != 0) return;
  bool reboot = false;
  const Result result = profile ? apply(req, reboot) : adminAction(req, change);
  publish(result, nonce);
  if (reboot) restartAt = millis() + 700;
}
}  // namespace MobileSetup
