# ESP32 Morphing Clock Shield Code

## Info

This is my version of the awesome morphing clock project. See [original project](https://github.com/bogd/esp32-morphing-clock) for the original features.

Original project has hard coded network and MQTT settings. I have added a setup access point (AP) mode with a web page to configure the SSID and MQTT server settings.

HUB 75 wiring is based on this PCB [https://github.com/rorosaurus/esp32-hub75-driver](https://github.com/rorosaurus/esp32-hub75-driver)  
which works well for 64x128 2.5mm displays

## Before You Start

This requires PlatformIO (and if you are not already using it, do yourself a favor and learn - I have waited way too long before moving to PlatformIO, and I truly regret not doing that sooner! :) ).

You will need some external components in order for all the features to work:

-   Weather display uses [wttr.in](http://wttr.in) JSON REST endpoint.
-   Temperature/humidity/message display uses MQTT only when MQTT is enabled in runtime configuration.
-   OTA updates need a web server that serves firmware binaries. OTA trigger is handled via MQTT update topic when MQTT is enabled.

## Runtime Configuration Portal

WiFi, MQTT, and weather location settings are now configured at runtime through the built-in captive portal.

Configuration behavior:

-   On first boot (or failed WiFi connect), the device starts AP mode and opens the config portal.
-   You can re-open the portal at any time by long-pressing the configured button for about 3 seconds.
-   Saved settings are persisted in NVS (Preferences) and used after reboot.

Portal fields:

-   WiFi mode and credentials (STA/AP), provided by WiFiConfigManager.
-   MQTT enabled or disabled.
-   MQTT server, port, client ID, username, password.
-   MQTT message topic to listen for.
-   [wttr.in](http://wttr.in) location (optional, leave blank so wttr guesses location).

Weather behavior:

-   Forecast now uses a 3-day horizon from wttr JSON.
-   The display shows today weather icon, next two-day forecast icons, today temperature range, and today wind.

When MQTT is disabled:

-   Clock, time sync, and weather features continue to run.
-   No MQTT subscriptions are made.
-   OTA trigger via MQTT is unavailable.

## Credentials Files

The runtime portal is the primary configuration path. The following header values are used as first-boot defaults and fallback values:

-   include/creds\_mqtt.h
-   include/creds\_accuweather.h (contains WEATHER\_LOCATION\_DEFAULT; file name retained for compatibility)

For safe setup in a new clone:

-   Copy include/creds\_mqtt.h.sample to include/creds\_mqtt.h and set placeholder defaults.
-   Copy include/client.crt.h.sample to include/client.crt.h only if using MQTT TLS.
-   Copy include/client.key.h.sample to include/client.key.h only if using MQTT TLS.
-   Copy include/server\_mqtt.crt.h.sample to include/server\_mqtt.crt.h only if using MQTT TLS.

Notes:

-   MQTT TLS certificates are only required when MQTT\_USE\_SSL is enabled in include/config.h.
-   After first successful portal save, changing include/creds\_mqtt.h values does not overwrite saved runtime values unless NVS is cleared.