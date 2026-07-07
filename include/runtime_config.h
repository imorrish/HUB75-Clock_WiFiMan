#ifndef RUNTIME_CONFIG_H
#define RUNTIME_CONFIG_H

#include <Arduino.h>

struct RuntimeConfig {
  bool mqttEnabled;
  char mqttServer[64];
  uint16_t mqttPort;
  char mqttClientId[64];
  char mqttUsername[64];
  char mqttPassword[64];
  char mqttMessageTopic[128];
  char weatherLocation[64];
};

bool runtimeConfigLoad();
bool runtimeConfigSave(const RuntimeConfig& config);
const RuntimeConfig& runtimeConfigGet();

#endif