
#include <Arduino.h>
//#include <ESP8266WiFi.h>
#include <PubSubClient.h>

#include "common.h"
#include "mqtt.h"
#include "creds_mqtt.h"
#include "ota_update.h"

char mqtt_buffer[MQTT_BUFMAX];
char mqtt_message_topic[128] = MQTT_MESSAGE_SENSOR_TOPIC;
char mqtt_client_id[64] = MQTT_CLIENT_ID;
char mqtt_username[64] = MQTT_USERNAME;
char mqtt_password[64] = MQTT_PASSWORD;
unsigned long lastMqttReconnectAttempt = 0;
constexpr unsigned long MQTT_RECONNECT_INTERVAL_MS = 5000;

void mqtt_setCredentials(const char* clientId, const char* username, const char* password) {
  if (clientId != nullptr && clientId[0] != '\0') {
    strncpy(mqtt_client_id, clientId, sizeof(mqtt_client_id) - 1);
    mqtt_client_id[sizeof(mqtt_client_id) - 1] = '\0';
  }

  if (username != nullptr) {
    strncpy(mqtt_username, username, sizeof(mqtt_username) - 1);
    mqtt_username[sizeof(mqtt_username) - 1] = '\0';
  }

  if (password != nullptr) {
    strncpy(mqtt_password, password, sizeof(mqtt_password) - 1);
    mqtt_password[sizeof(mqtt_password) - 1] = '\0';
  }
}

void mqtt_setMessageTopic(const char* topic) {
  if (topic == nullptr || topic[0] == '\0') {
    strncpy(mqtt_message_topic, MQTT_MESSAGE_SENSOR_TOPIC, sizeof(mqtt_message_topic) - 1);
    mqtt_message_topic[sizeof(mqtt_message_topic) - 1] = '\0';
    return;
  }

  strncpy(mqtt_message_topic, topic, sizeof(mqtt_message_topic) - 1);
  mqtt_message_topic[sizeof(mqtt_message_topic) - 1] = '\0';
}

void mqtt_configureServer(const char* server, uint16_t port) {
  if (server == nullptr || server[0] == '\0') {
    client.setServer(MQTT_SERVER, MQTT_PORT);
    return;
  }

  client.setServer(server, port);
}

void mqtt_callback(char* topic, byte* payload, unsigned int length) {
  // handle message arrived
  /*
  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("] ");
  for (unsigned int i = 0; i < length; i++) {
    Serial.print((char)payload[i]);
  }
  Serial.println();
  */

  if ( strcmp(topic, mqtt_message_topic) == 0) {
    payload[length]=0;
    sensorMsg = "";
  for (unsigned int i=0;i<length;i++) {
      sensorMsg += (char)payload[i];
  }
    //sensorMsg = (char *)payload; is this needed?
    lastSensorRead = millis();
    sensorDead = false;
    newSensorData = true;
  }

  if ( strcmp(topic, MQTT_TEMPERATURE_SENSOR_TOPIC) == 0) {
    payload[length]=0;
    sensorTemp = atof((char *)payload);
    lastSensorRead = millis();
    sensorDead = false;
    newSensorData = true;
  }

  if ( strcmp(topic, MQTT_HUMIDITY_SENSOR_TOPIC) == 0) {
    payload[length] = 0;
    sensorHumi = atoi((char *)payload);
    lastSensorRead = millis();
    sensorDead = false;
    newSensorData = true;
  }

  if ( strcmp(topic, MQTT_UPDATE_CMD_TOPIC)==0 ) {
    Serial.println("Starting update process...");
    // Start update if a 1 was received as first character
    if ((char)payload[0] == '1') {
      perform_update();
    }
  }
}

bool reconnectIfNeeded() {
  if (!mqttEnabledRuntime) {
    return false;
  }

  if (client.connected()) {
    return true;
  }

  if (WiFi.status() != WL_CONNECTED) {
    return false;
  }

  const unsigned long now = millis();
  if (now - lastMqttReconnectAttempt < MQTT_RECONNECT_INTERVAL_MS) {
    return false;
  }

  lastMqttReconnectAttempt = now;
  Serial.print("Connecting to MQTT node...");
  if (client.connect(mqtt_client_id, mqtt_username, mqtt_password)) {
    Serial.println("[DONE]");
    Serial.println("Subscribing to topics:");
    Serial.println(MQTT_UPDATE_CMD_TOPIC);
    Serial.println(MQTT_TEMPERATURE_SENSOR_TOPIC);
    Serial.println(MQTT_HUMIDITY_SENSOR_TOPIC);
    Serial.println(mqtt_message_topic);
    Serial.println("... done");

    client.subscribe(MQTT_UPDATE_CMD_TOPIC);
    client.subscribe(MQTT_TEMPERATURE_SENSOR_TOPIC);
    client.subscribe(MQTT_HUMIDITY_SENSOR_TOPIC);
    client.subscribe(mqtt_message_topic);
    return true;
  }

  logStatusMessage("MQTT x");
  Serial.print("[FAILED] [ rc = ");
  Serial.print(client.state());
  Serial.println(" : retrying]");
  return false;
}
