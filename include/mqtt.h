#ifndef MQTT_H
#define MQTT_H

#include <Arduino.h>

#define MQTT_BUFMAX 200

void mqtt_setMessageTopic(const char* topic);
void mqtt_setCredentials(const char* clientId, const char* username, const char* password);
void mqtt_configureServer(const char* server, uint16_t port);
void mqtt_callback(char* topic, byte* payload, unsigned int length);
bool reconnectIfNeeded();

#endif