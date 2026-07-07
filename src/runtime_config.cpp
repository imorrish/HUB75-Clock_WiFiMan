#include "runtime_config.h"

#include <Preferences.h>
#include <string.h>

#include "creds_mqtt.h"
#include "creds_accuweather.h"

namespace {
constexpr const char* kPrefsNs = "clockcfg";
constexpr uint16_t kConfigVersion = 1;

RuntimeConfig g_runtimeConfig = {
  true,
  MQTT_SERVER,
  MQTT_PORT,
  MQTT_CLIENT_ID,
  MQTT_USERNAME,
  MQTT_PASSWORD,
  MQTT_MESSAGE_SENSOR_TOPIC,
  WEATHER_LOCATION_DEFAULT,
};

void copyBounded(char* dest, size_t destSize, const char* src) {
  if (destSize == 0) {
    return;
  }

  if (src == nullptr) {
    dest[0] = '\0';
    return;
  }

  strncpy(dest, src, destSize - 1);
  dest[destSize - 1] = '\0';
}

void applyDefaults(RuntimeConfig* config) {
  config->mqttEnabled = true;
  copyBounded(config->mqttServer, sizeof(config->mqttServer), MQTT_SERVER);
  config->mqttPort = MQTT_PORT;
  copyBounded(config->mqttClientId, sizeof(config->mqttClientId), MQTT_CLIENT_ID);
  copyBounded(config->mqttUsername, sizeof(config->mqttUsername), MQTT_USERNAME);
  copyBounded(config->mqttPassword, sizeof(config->mqttPassword), MQTT_PASSWORD);
  copyBounded(config->mqttMessageTopic, sizeof(config->mqttMessageTopic), MQTT_MESSAGE_SENSOR_TOPIC);
  copyBounded(config->weatherLocation, sizeof(config->weatherLocation), WEATHER_LOCATION_DEFAULT);
}

void sanitize(RuntimeConfig* config) {
  if (config->mqttPort == 0) {
    config->mqttPort = MQTT_PORT;
  }

  if (config->mqttServer[0] == '\0') {
    copyBounded(config->mqttServer, sizeof(config->mqttServer), MQTT_SERVER);
  }

  if (config->mqttMessageTopic[0] == '\0') {
    copyBounded(config->mqttMessageTopic, sizeof(config->mqttMessageTopic), MQTT_MESSAGE_SENSOR_TOPIC);
  }

  if (config->mqttClientId[0] == '\0') {
    copyBounded(config->mqttClientId, sizeof(config->mqttClientId), MQTT_CLIENT_ID);
  }

  if (config->weatherLocation[0] == '\0') {
    copyBounded(config->weatherLocation, sizeof(config->weatherLocation), WEATHER_LOCATION_DEFAULT);
  }
}
}

bool runtimeConfigSave(const RuntimeConfig& config) {
  RuntimeConfig tmp = config;
  sanitize(&tmp);

  Preferences prefs;
  if (!prefs.begin(kPrefsNs, false)) {
    return false;
  }

  prefs.putUShort("ver", kConfigVersion);
  prefs.putBool("mqttEn", tmp.mqttEnabled);
  prefs.putString("mSrv", tmp.mqttServer);
  prefs.putUShort("mPort", tmp.mqttPort);
  prefs.putString("mCid", tmp.mqttClientId);
  prefs.putString("mUser", tmp.mqttUsername);
  prefs.putString("mPass", tmp.mqttPassword);
  prefs.putString("mMsgTop", tmp.mqttMessageTopic);
  prefs.putString("wLoc", tmp.weatherLocation);
  prefs.end();

  g_runtimeConfig = tmp;
  return true;
}

bool runtimeConfigLoad() {
  Preferences prefs;
  if (!prefs.begin(kPrefsNs, false)) {
    return false;
  }

  const uint16_t storedVersion = prefs.getUShort("ver", 0);
  RuntimeConfig loaded = g_runtimeConfig;

  if (storedVersion != kConfigVersion) {
    applyDefaults(&loaded);
    prefs.end();
    return runtimeConfigSave(loaded);
  }

  loaded.mqttEnabled = prefs.getBool("mqttEn", true);

  copyBounded(loaded.mqttServer, sizeof(loaded.mqttServer), prefs.getString("mSrv", MQTT_SERVER).c_str());
  loaded.mqttPort = prefs.getUShort("mPort", MQTT_PORT);
  copyBounded(loaded.mqttClientId, sizeof(loaded.mqttClientId), prefs.getString("mCid", MQTT_CLIENT_ID).c_str());
  copyBounded(loaded.mqttUsername, sizeof(loaded.mqttUsername), prefs.getString("mUser", MQTT_USERNAME).c_str());
  copyBounded(loaded.mqttPassword, sizeof(loaded.mqttPassword), prefs.getString("mPass", MQTT_PASSWORD).c_str());
  copyBounded(loaded.mqttMessageTopic, sizeof(loaded.mqttMessageTopic), prefs.getString("mMsgTop", MQTT_MESSAGE_SENSOR_TOPIC).c_str());
  copyBounded(loaded.weatherLocation, sizeof(loaded.weatherLocation), prefs.getString("wLoc", WEATHER_LOCATION_DEFAULT).c_str());

  prefs.end();

  sanitize(&loaded);
  g_runtimeConfig = loaded;
  return true;
}

const RuntimeConfig& runtimeConfigGet() {
  return g_runtimeConfig;
}