#pragma once
// Only persist a configuration that the access point has successfully started.
static bool wifiApChange(const String &ssid, const String &password) {
  if (!wifiApConfigValid(ssid,password)) return false;
  const String oldSsid=wifiApActiveSsid, oldPassword=wifiApActivePassword;
  if (oldSsid==ssid && oldPassword==password) return true;
  if (wifiApActivate(ssid,password) && wifiApPersistConfig(ssid,password)) return true;
  // A failed custom configuration must not open the network with a public default.
  if (!wifiApConfigValid(oldSsid,oldPassword) || !wifiApActivate(oldSsid,oldPassword)) {
    WiFi.softAPdisconnect(true); wifiApActiveSsid=""; wifiApActivePassword="";
  }
  return false;
}
