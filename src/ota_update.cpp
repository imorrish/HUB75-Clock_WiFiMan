
#include <ESP32httpUpdate.h>
//#include <ESP8266WiFi.h>

#include "common.h"
#include "config.h"
#include "creds_mqtt.h"
#include "ota_update.h"
#include "rgb_display.h"
#include "runtime_config.h"

String buildOtaUrl() {
  const RuntimeConfig& cfg = runtimeConfigGet();
  if (cfg.mqttServer[0] == '\0') {
    return OTA_URL;
  }

  String url = "http://";
  url += cfg.mqttServer;
  url += ":8080/";
  url += MQTT_HOSTNAME;
  url += ".bin";
  return url;
}

void perform_update() {
  const String otaUrl = buildOtaUrl();
  //Warn before performing update
  Serial.print("Starting OTA update from: ");
  Serial.println(otaUrl);
  logStatusMessage("OTA");
  delay(500);

  // ESPhttpUpdate.update("sass.ro", 80, OTA_FILENAME);
  t_httpUpdate_return ret = ESPhttpUpdate.update(otaUrl);
  
  switch (ret) {
      case HTTP_UPDATE_FAILED:
        Serial.printf("HTTP_UPDATE_FAILED Error (%d): %s", ESPhttpUpdate.getLastError(), ESPhttpUpdate.getLastErrorString().c_str());
        logStatusMessage("xxx");
        break;

      case HTTP_UPDATE_NO_UPDATES:
        Serial.println("HTTP_UPDATE_NO_UPDATES");
        logStatusMessage("No updt");
        break;

      case HTTP_UPDATE_OK:
        Serial.println("HTTP_UPDATE_OK");
        logStatusMessage("Updt OK!");
        break;
  }
}