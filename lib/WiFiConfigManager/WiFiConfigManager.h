#ifndef WIFI_CONFIG_MANAGER_H
#define WIFI_CONFIG_MANAGER_H

#include <Arduino.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <WebServer.h>

enum WiFiMode {
  MODE_STA,
  MODE_AP
};

typedef String (*WiFiConfigExtraHtmlCallback)();
typedef void (*WiFiConfigExtraSaveCallback)(WebServer* server);

class WiFiConfigManager {
public:
  WiFiConfigManager();
  void beginAndRunInBackground(int core = 0);
  void clearAllCredentials();
  void startConfigPortalBlocking();
  bool isPortalRunning() const;

  void setExtraConfigCallbacks(WiFiConfigExtraHtmlCallback htmlCb, WiFiConfigExtraSaveCallback saveCb);

private:
  void startConfigPortal(const char* apSsid);
  void handleRoot();
  void handleSave();
  void portalLoop();
  static void taskRunner(void* parameter);

  Preferences _preferences;
  WebServer* _server = nullptr;
  DNSServer* _dnsServer = nullptr;

  const char* _namespace = "wifi-config";
  const char* _modeKey = "wifi_mode";
  const char* _staSsidKey = "sta_ssid";
  const char* _staPassKey = "sta_pass";
  const char* _apSsidKey = "ap_ssid";
  const char* _apPassKey = "ap_pass";

  volatile bool _portalRunning = false;
  WiFiConfigExtraHtmlCallback _extraHtmlCb = nullptr;
  WiFiConfigExtraSaveCallback _extraSaveCb = nullptr;
};

#endif