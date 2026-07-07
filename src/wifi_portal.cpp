#include "wifi_portal.h"

#include <WiFi.h>
#include <WiFiConfigManager.h>

#include "config.h"
#include "runtime_config.h"

namespace {
WiFiConfigManager g_wifiManager;
unsigned long g_buttonPressStart = 0;
bool g_portalActive = false;
constexpr unsigned long kPortalPressMillis = 3000;

String extraConfigHtml() {
  const RuntimeConfig& cfg = runtimeConfigGet();
  String html;
  html.reserve(1200);
  html += "<div class=\"section\">";
  html += "<h3>MQTT Settings</h3>";
  html += "<label><input type=\"checkbox\" name=\"mqtt_enabled\" value=\"1\"";
  if (cfg.mqttEnabled) {
    html += " checked";
  }
  html += "> Enable MQTT</label>";
  html += "<label for=\"mqtt_server\">MQTT Server</label>";
  html += "<input type=\"text\" id=\"mqtt_server\" name=\"mqtt_server\" value=\"" + String(cfg.mqttServer) + "\">";
  html += "<label for=\"mqtt_port\">MQTT Port</label>";
  html += "<input type=\"number\" id=\"mqtt_port\" name=\"mqtt_port\" min=\"1\" max=\"65535\" value=\"" + String(cfg.mqttPort) + "\">";
  html += "<label for=\"mqtt_client_id\">MQTT Client ID</label>";
  html += "<input type=\"text\" id=\"mqtt_client_id\" name=\"mqtt_client_id\" value=\"" + String(cfg.mqttClientId) + "\">";
  html += "<label for=\"mqtt_username\">MQTT Username</label>";
  html += "<input type=\"text\" id=\"mqtt_username\" name=\"mqtt_username\" value=\"" + String(cfg.mqttUsername) + "\">";
  html += "<label for=\"mqtt_password\">MQTT Password</label>";
  html += "<input type=\"password\" id=\"mqtt_password\" name=\"mqtt_password\" value=\"" + String(cfg.mqttPassword) + "\">";
  html += "<label for=\"mqtt_message_topic\">Message Topic To Listen</label>";
  html += "<input type=\"text\" id=\"mqtt_message_topic\" name=\"mqtt_message_topic\" value=\"" + String(cfg.mqttMessageTopic) + "\">";
  html += "<h3>Weather Settings</h3>";
  html += "<label for=\"weather_location\">wttr.in Location (optional)</label>";
  html += "<input type=\"text\" id=\"weather_location\" name=\"weather_location\" placeholder=\"Leave blank for auto location\" value=\"" + String(cfg.weatherLocation) + "\">";
  html += "</div>";
  return html;
}

void saveExtraConfig(WebServer* server) {
  RuntimeConfig cfg = runtimeConfigGet();
  cfg.mqttEnabled = server->hasArg("mqtt_enabled");

  if (server->hasArg("mqtt_server")) {
    String val = server->arg("mqtt_server");
    val.trim();
    strncpy(cfg.mqttServer, val.c_str(), sizeof(cfg.mqttServer) - 1);
    cfg.mqttServer[sizeof(cfg.mqttServer) - 1] = '\0';
  }

  if (server->hasArg("mqtt_port")) {
    int port = server->arg("mqtt_port").toInt();
    if (port > 0 && port < 65536) {
      cfg.mqttPort = static_cast<uint16_t>(port);
    }
  }

  if (server->hasArg("mqtt_client_id")) {
    String val = server->arg("mqtt_client_id");
    val.trim();
    strncpy(cfg.mqttClientId, val.c_str(), sizeof(cfg.mqttClientId) - 1);
    cfg.mqttClientId[sizeof(cfg.mqttClientId) - 1] = '\0';
  }

  if (server->hasArg("mqtt_username")) {
    String val = server->arg("mqtt_username");
    strncpy(cfg.mqttUsername, val.c_str(), sizeof(cfg.mqttUsername) - 1);
    cfg.mqttUsername[sizeof(cfg.mqttUsername) - 1] = '\0';
  }

  if (server->hasArg("mqtt_password")) {
    String val = server->arg("mqtt_password");
    strncpy(cfg.mqttPassword, val.c_str(), sizeof(cfg.mqttPassword) - 1);
    cfg.mqttPassword[sizeof(cfg.mqttPassword) - 1] = '\0';
  }

  if (server->hasArg("mqtt_message_topic")) {
    String val = server->arg("mqtt_message_topic");
    val.trim();
    strncpy(cfg.mqttMessageTopic, val.c_str(), sizeof(cfg.mqttMessageTopic) - 1);
    cfg.mqttMessageTopic[sizeof(cfg.mqttMessageTopic) - 1] = '\0';
  }

  if (server->hasArg("weather_location")) {
    String val = server->arg("weather_location");
    val.trim();
    strncpy(cfg.weatherLocation, val.c_str(), sizeof(cfg.weatherLocation) - 1);
    cfg.weatherLocation[sizeof(cfg.weatherLocation) - 1] = '\0';
  }

  runtimeConfigSave(cfg);
}

bool isButtonPressed() {
  return digitalRead(BUTTON1_PIN) == LOW;
}
}

void wifiPortalBegin() {
  g_wifiManager.setExtraConfigCallbacks(extraConfigHtml, saveExtraConfig);
  g_wifiManager.beginAndRunInBackground(0);
}

void wifiPortalLoop() {
  if (g_portalActive) {
    return;
  }

  if (isButtonPressed()) {
    if (g_buttonPressStart == 0) {
      g_buttonPressStart = millis();
      return;
    }

    if (millis() - g_buttonPressStart >= kPortalPressMillis) {
      g_portalActive = true;
      g_wifiManager.startConfigPortalBlocking();
      g_portalActive = false;
      g_buttonPressStart = 0;
    }
    return;
  }

  g_buttonPressStart = 0;
}

bool wifiPortalIsConnected() {
  return WiFi.status() == WL_CONNECTED;
}

bool wifiPortalIsActive() {
  return g_wifiManager.isPortalRunning();
}