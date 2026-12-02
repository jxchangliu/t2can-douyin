#pragma once
// ══ 免责声明门：用户同意后才能使用（NVS 持久化，同意一次即可）══
static bool disclaimerAgreed = false;
static void disclaimerLoad() {
  Preferences prefs;
  if (prefs.begin("disclaim", true)) {
    disclaimerAgreed = prefs.getBool("ok", false);
    prefs.end();
  }
}
static bool disclaimerAgree() {
  Preferences prefs;
  if (!prefs.begin("disclaim", false)) return false;
  const bool saved = prefs.putBool("ok", true) == sizeof(uint8_t);
  prefs.end();
  if (saved) disclaimerAgreed = true;
  return saved;
}
