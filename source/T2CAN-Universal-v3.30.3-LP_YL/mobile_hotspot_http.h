#pragma once
// Called only on Arduino WebServer's task, the same owner that handles BLE setup writes.
static bool isHotspotClient() {
  const IPAddress local = WiFi.softAPIP(), peer = server.client().remoteIP();
  if (!uint32_t(local) || server.client().localIP() != local || peer == local) return false;
  return peer[0] == local[0] && peer[1] == local[1] && peer[2] == local[2] && peer[3] != 0 && peer[3] != 255;
}
static bool mobileHttpAllowed() {
  server.sendHeader("Cache-Control", "no-store");
  if (!isHotspotClient() || server.hasHeader("Origin") || server.header("X-TeHaoWu-Client") != "mobile-1") {
    server.send(403, "application/json", "{\"error\":\"join-device-hotspot\"}"); return false;
  }
  if (!MobileSetup::owned || vehicleProfileNvsError || bootLoopSafeMode || MobileSetup::saved.pending || MobileSetup::restartAt) {
    server.send(409, "application/json", "{\"error\":\"activate-module-first\"}"); return false;
  }
  return true;
}
static String mobileHex(const uint8_t *p, size_t n) {
  static constexpr char digits[]="0123456789abcdef"; String s; s.reserve(2*n);
  for (size_t i=0;i<n;++i) {s+=digits[p[i]>>4]; s+=digits[p[i]&15];} return s;
}
static int mobileNibble(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}
static void httpMobileSession() {
  if (!mobileHttpAllowed()) return;
  using namespace MobileSetup;
  String reply; JsonWriterArduino j(reply); j.boolean("ok",true); j.u32("protocol",1);
  j.string("owner",mobileHex(status+28,16)); j.string("boot",mobileHex(status+44,8));
  j.string("challenge",mobileHex(status+12,16)); j.string("receipt",mobileHex(status+52,16)); j.u32("result",status[10]);
  j.string("ssid",wifiApJsonEscape(wifiApActiveSsid)); j.finish(); server.send(200,"application/json",reply);
}
static void httpMobileAccess(bool changePassword) {
  if (!mobileHttpAllowed()) return;
  using namespace MobileSetup;
  Request req{}; String body = server.arg("plain");
  if (!body.length() || body.length()%2 || body.length()>2*maxMessageLength) {server.send(400,"application/json","{\"error\":\"bad-frame\"}");return;}
  req.length=body.length()/2;
  for (size_t i=0;i<req.length;++i) {
    const int a=mobileNibble(body[2*i]), b=mobileNibble(body[2*i+1]);
    if (a<0 || b<0) {server.send(400,"application/json","{\"error\":\"bad-hex\"}");return;}
    req.bytes[i]=uint8_t(a*16+b);
  }
  if (changePassword) {
    if (req.length<20 || memcmp(req.bytes,"THW1",4) || memcmp(req.bytes+4,status+12,16)) {
      server.send(409,"application/json","{\"error\":\"refresh-session\"}");return;
    }
    Result r=adminAction(req,true,false);
    if (r!=accepted) {server.send(r==invalidPassword?400:403,"application/json","{\"error\":\"password-rejected\"}");return;}
    server.sendHeader("Connection","close"); server.send(202,"application/json","{\"accepted\":true}");
    delay(450);
    const size_t index=4+challengeSize+publicSize+credentialSize;
    r=mobileSetHotspotPassword(req.bytes+index+1,req.bytes[index])?accepted:hotspotError;
    publish(r,req.bytes+4);
    return;
  }
  uint8_t ticket[credentialSize];
  const Result result=enrollOnHotspot(req.bytes,req.length,ticket);
  if (result==accepted) {
    server.send(200,"application/json",String("{\"credential\":\"")+mobileHex(ticket,sizeof(ticket))+"\"}");
    return;
  }
  server.send(result==staleRequest ? 409 : result==storageError ? 503 : 403,
              "application/json","{\"error\":\"enrollment-rejected\"}");
}
