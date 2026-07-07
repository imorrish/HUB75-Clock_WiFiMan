#ifndef WIFI_PORTAL_H
#define WIFI_PORTAL_H

#include <Arduino.h>

void wifiPortalBegin();
void wifiPortalLoop();
bool wifiPortalIsConnected();
bool wifiPortalIsActive();

#endif