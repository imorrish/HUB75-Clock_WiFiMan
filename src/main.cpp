/*
ESP32 Matrix Clock - Copyright (C) 2021 Bogdan Sass

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 3 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <https://www.gnu.org/licenses/>.
*/

#include <Ticker.h>
#include <esp_task_wdt.h>

#include "main.h"
#include "common.h"
#include "rgb_display.h"
#include "mqtt.h"
#include "creds_mqtt.h"
#include "runtime_config.h"
#include "wifi_portal.h"
#include "clock.h"
#include "weather.h"
#include "buzzer.h"

Ticker displayTicker;
unsigned long prevEpoch;
unsigned long lastNTPUpdate;
unsigned long lastWeatherUpdate;

//Just a blinking heart to show the main thread is still alive...
bool blinkOn;

void setup(){
  display_init();

  Serial.begin(115200);
  delay(10);

  pinMode(BUTTON1_PIN, INPUT_PULLUP);

  logStatusMessage("Buzzer");
  buzzer_init();
  buzzer_tone(500, 300);
  displayTest(300);
  
  logStatusMessage("WiFi...");
  runtimeConfigLoad();
  const RuntimeConfig& cfg = runtimeConfigGet();
  mqttEnabledRuntime = cfg.mqttEnabled;
  wifiPortalBegin();
  unsigned long wifiWaitStart = millis();
  while (!wifiPortalIsConnected() && millis() - wifiWaitStart < 15000) {
    delay(250);
  }
  if (wifiPortalIsConnected()) {
    Serial.println("WiFi connected.");
  } else {
    Serial.println("WiFi not connected yet, continuing startup.");
  }
  logStatusMessage("WiFi ok");

  logStatusMessage("time");
  // configTime(TIMEZONE_DELTA_SEC, TIMEZONE_DST_SEC, "ro.pool.ntp.org");
  configTzTime(TIMEZONE_CODE, "ro.pool.ntp.org");
  lastNTPUpdate = millis();
  logStatusMessage("NTP ok");

  logStatusMessage("weather");
  getWeatherData();
  lastWeatherUpdate = millis();
  logStatusMessage("W ok");

logStatusMessage("MQTT");

#ifdef MQTT_USE_SSL
 wifiClient.setCACert(server_crt_str);       
 wifiClient.setCertificate(client_crt_str);  
 wifiClient.setPrivateKey(client_key_str);   
#endif

client.setCallback(mqtt_callback);
mqtt_configureServer(cfg.mqttServer, cfg.mqttPort);
mqtt_setCredentials(cfg.mqttClientId, cfg.mqttUsername, cfg.mqttPassword);
mqtt_setMessageTopic(cfg.mqttMessageTopic);
if (mqttEnabledRuntime) {
  reconnectIfNeeded();
}
lastStatusSend = 0;
logStatusMessage("MQTT ok");
  //logStatusMessage("TSL...");
 //tslConfigureSensor();
  //logStatusMessage("TSL ok");

  logStatusMessage("Watcher");
  esp_task_wdt_init(WDT_TIMEOUT, true);
  esp_task_wdt_add(NULL);
  logStatusMessage(":-)");

  //logStatusMessage(WiFi.localIP().toString());
  //drawTestBitmap();
  displayWeatherData();
  
  displayTicker.attach_ms(30, displayUpdater);
  
  //buzzer_tone(1000, 300);
}

uint8_t wheelval = 0;
void loop() {
  static bool portalBannerShown = false;
  static bool prevShowConfigReq = false;

  wifiPortalLoop();

  const bool showConfigReq = wifiPortalIsActive() && (WiFi.getMode() & WIFI_AP) && !wifiPortalIsConnected();
  if (showConfigReq) {
    if (!portalBannerShown) {
      sensorMsg = "config req";
      sensorDead = false;
      newSensorData = true;
      portalBannerShown = true;
    }
  } else {
    portalBannerShown = false;

    if (prevShowConfigReq) {
      if (millis() - lastSensorRead > 1000 * SENSOR_DEAD_INTERVAL_SEC) {
        sensorDead = true;
      }
      newSensorData = true;
    }
  }

  prevShowConfigReq = showConfigReq;

  if (mqttEnabledRuntime) {
    reconnectIfNeeded();
    client.loop();
  } else {
    sensorDead = true;
    newSensorData = false;
  }

  // Periodically refresh NTP time
  if (millis() - lastNTPUpdate > 1000*NTP_REFRESH_INTERVAL_SEC) {
    logStatusMessage("NTP");
    // configTime(TIMEZONE_DELTA_SEC, TIMEZONE_DST_SEC, "ro.pool.ntp.org");
    configTzTime(TIMEZONE_CODE, "ro.pool.ntp.org");
    lastNTPUpdate = millis();
  }

  // Periodically refresh weather forecast
  if (millis() - lastWeatherUpdate > 1000 * WEATHER_REFRESH_INTERVAL_SEC) {
    //logStatusMessage("Weather refresh");
    getWeatherData();
    displayWeatherData();
    lastWeatherUpdate = millis();
  }

  //Do we need to clear the status message from the screen?
  if (logMessageActive) {
    if (millis() > messageDisplayMillis + LOG_MESSAGE_PERSISTENCE_MSEC) {
      clearStatusMessage();
      //drawTestBitmap();
    }
  }

  //Do we have new sensor data?
  if (newSensorData) {
    //logStatusMessage("Sensor data in");
    displaySensorData();
    //displayTodaysWeather();
  }

  // Is the sensor data too old?
  if (millis() - lastSensorRead > 1000*SENSOR_DEAD_INTERVAL_SEC) {
    sensorDead = true;
    //displaySensorData();
    //displayTodaysWeather();
  }

  heartBeat = !heartBeat;
  drawHeartBeat();
  if (millis() - lastLightRead > 1000*LIGHT_READ_INTERVAL_SEC) {
    //lightUpdate();
    //displayTodaysWeather();
  } 

  //Reset the watchdog timer as long as the main task is running
  esp_task_wdt_reset();
  delay(800);
}

void displayUpdater() {
  if(!getLocalTime(&timeinfo)){
    logStatusMessage("time x");
    return;
  }

  unsigned long epoch = mktime(&timeinfo);
  if (epoch != prevEpoch) {
    displayClock();
    prevEpoch = epoch;
  }
}

void lightUpdate() {
  float tslData = tslGetLux();
  lastLightRead = millis();
  if ((tslData >=0 ) && (tslData <= LIGHT_THRESHOLD)) {
    displayLightData(tslData);
  }
}

//TODO: http://www.rinkydinkelectronics.com/t_imageconverter565.php

//TODO - add heartbeat in loop(), reboot in interrupt if heartbeat lost (sometimes the system hangs during OTA request)
//https://iotassistant.io/esp32/enable-hardware-watchdog-timer-esp32-arduino-ide/

//TODO - get and print weather forecast every X interval (4h?)
//TODO - use light sensor data to set display brightness
//TODO - add option to turn off display via MQTT
//TODO - replace bitmap arrays with color565 values!
//TODO - add event-based wifi disconnect/reconnect - https://randomnerdtutorials.com/solved-reconnect-esp32-to-wifi/

//TODO - check asynchronously for buzzer stop
//TODO - move TSL read to async task
