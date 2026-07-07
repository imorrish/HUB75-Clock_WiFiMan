#include "weather.h"
#include "common.h"
#include "creds_accuweather.h"
#include "runtime_config.h"

#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <ctype.h>
#include <string.h>
//#include <Fonts/FreeSerifBold12pt7b.h>

uint8_t forecast5Days[5] = {0,0,0,0,0};
int8_t minTempToday = 0;
int8_t maxTempToday = 0;
int16_t windTodayKmph = 0;
char windTodayDir[4] = "-";


//Source: http://www.newdesignfile.com/post_pixelated-graphic-arts_325919/

//12x20
uint32_t static minion[] = {
  0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 
  0x000000, 0x000000, 0x000000, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0x000000, 0x000000, 0x000000, 
  0x000000, 0x000000, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0xAFAFAF, 0xAFAFAF, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0x000000, 0x000000, 
  0x000000, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0xAFAFAF, 0xFFFFFF, 0xFFFFFF, 0xAFAFAF, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0x000000, 
  0x000000, 0x000000, 0x000000, 0xAFAFAF, 0xFFFFFF, 0x000000, 0x000000, 0xFFFFFF, 0xAFAFAF, 0x000000, 0x000000, 0x000000, 
  0x000000, 0x000000, 0x000000, 0xAFAFAF, 0xFFFFFF, 0x000000, 0x000000, 0xFFFFFF, 0xAFAFAF, 0x000000, 0x000000, 0x000000, 
  0x000000, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0xAFAFAF, 0xFFFFFF, 0xFFFFFF, 0xAFAFAF, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0x000000, 
  0x000000, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0xAFAFAF, 0xAFAFAF, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0x000000, 
  0x000000, 0xFFFF00, 0xFFFF00, 0x000000, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0x000000, 0xFFFF00, 0xFFFF00, 0x000000, 
  0x000000, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0x000000, 0x000000, 0x000000, 0x000000, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0x000000, 
  0x000000, 0x0000FF, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0x0000FF, 0x000000, 
  0x000000, 0xFFFF00, 0x0000FF, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0x0000FF, 0xFFFF00, 0x000000, 
  0x000000, 0XFFFF00, 0xFFFF00, 0x0000FF, 0x0000FF, 0x0000FF, 0x0000FF, 0x0000FF, 0x0000FF, 0xFFFF00, 0xFFFF00, 0x000000, 
  0x000000, 0XFFFF00, 0x0000FF, 0x0000FF, 0x0000FF, 0x0000FF, 0x0000FF, 0x0000FF, 0x0000FF, 0x0000FF, 0xFFFF00, 0x000000, 
  0x000000, 0XFFFF00, 0x0000FF, 0x0000FF, 0x0000FF, 0x0000FF, 0x0000FF, 0x0000FF, 0x0000FF, 0x0000FF, 0xFFFF00, 0x000000, 
  0x000000, 0XFFFF00, 0x0000FF, 0x0000FF, 0x0000FF, 0x0000FF, 0x0000FF, 0x0000FF, 0x0000FF, 0x0000FF, 0xFFFF00, 0x000000, 
  0x000000, 0X000000, 0x0000FF, 0x0000FF, 0x0000FF, 0x0000FF, 0x0000FF, 0x0000FF, 0x0000FF, 0x0000FF, 0x000000, 0x000000, 
  0x000000, 0x000000, 0xFFFFFF, 0x000000, 0x000000, 0xFFFFFF, 0xFFFFFF, 0x000000, 0x000000, 0xFFFFFF, 0x000000, 0x000000, 
  0x000000, 0xFFFFFF, 0x000000, 0x000000, 0x000000, 0xFFFFFF, 0xFFFFFF, 0x000000, 0x000000, 0x000000, 0xFFFFFF, 0x000000,
  0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF
};

/* Python code to convert 8x8 icons:
test= [ 0x78, 0x84, 0x84, 0x84, 0x64, 0x44, 0x44, 0x38]  // Column-based, from a SURE 16x32 matrix

def convert(test, width, height, color):
   for y in range(height):
     for x in range(width):
       cr_bit = (test[x] >> (height-y-1)) & 0x01
       if (cr_bit==1):
         print("{:s}, ".format(color), end='')
       else: 
         print("0x000000, ", end='')
     print()
*/

uint32_t static sun_8x8[] = {
  0xFFFF00, 0x000000, 0x000000, 0xFFFF00, 0x000000, 0x000000, 0x000000, 0xFFFF00, 
  0x000000, 0xFFFF00, 0x000000, 0x000000, 0x000000, 0x000000, 0xFFFF00, 0x000000, 
  0x000000, 0x000000, 0x000000, 0xFFFF00, 0xFFFF00, 0x000000, 0x000000, 0x000000, 
  0x000000, 0x000000, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0x000000, 0xFFFF00, 
  0xFFFF00, 0x000000, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0xFFFF00, 0x000000, 0x000000, 
  0x000000, 0x000000, 0x000000, 0xFFFF00, 0xFFFF00, 0x000000, 0x000000, 0x000000, 
  0x000000, 0xFFFF00, 0x000000, 0x000000, 0x000000, 0x000000, 0xFFFF00, 0x000000, 
  0xFFFF00, 0x000000, 0x000000, 0x000000, 0xFFFF00, 0x000000, 0x000000, 0xFFFF00,
};

uint32_t static cloud_8x8[] = {
  0x000000, 0x00FFFF, 0x00FFFF, 0x00FFFF, 0x000000, 0x000000, 0x000000, 0x000000, 
  0x00FFFF, 0x000000, 0x000000, 0x000000, 0x00FFFF, 0x00FFFF, 0x00FFFF, 0x000000, 
  0x00FFFF, 0x000000, 0x000000, 0x000000, 0x00FFFF, 0x000000, 0x000000, 0x00FFFF, 
  0x00FFFF, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x00FFFF, 
  0x00FFFF, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x00FFFF, 
  0x000000, 0x00FFFF, 0x00FFFF, 0x00FFFF, 0x00FFFF, 0x00FFFF, 0x00FFFF, 0x000000, 
  0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 
  0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 
};

uint32_t static showers_8x8[] = {
  0x000000, 0x8000FF, 0x8000FF, 0x8000FF, 0x000000, 0x000000, 0x000000, 0x000000, 
  0x8000FF, 0x000000, 0x000000, 0x000000, 0x8000FF, 0x8000FF, 0x8000FF, 0x000000, 
  0x8000FF, 0x000000, 0x000000, 0x000000, 0x8000FF, 0x000000, 0x000000, 0x8000FF, 
  0x8000FF, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x8000FF, 
  0x8000FF, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x8000FF, 
  0x000000, 0x8000FF, 0x8000FF, 0x8000FF, 0x8000FF, 0x8000FF, 0x8000FF, 0x000000, 
  0x000000, 0x0000FF, 0x000000, 0x0000FF, 0x000000, 0x0000FF, 0x000000, 0x000000, 
  0x000000, 0x000000, 0x0000FF, 0x000000, 0x0000FF, 0x000000, 0x0000FF, 0x000000, 
};

uint32_t static rain_8x8[] = {
  0x000000, 0x0000FF, 0x000000, 0x0000FF, 0x000000, 0x0000FF, 0x000000, 0x0000FF, 
  0x0000FF, 0x000000, 0x0000FF, 0x000000, 0x0000FF, 0x000000, 0x0000FF, 0x000000, 
  0x000000, 0x0000FF, 0x000000, 0x0000FF, 0x000000, 0x0000FF, 0x000000, 0x0000FF, 
  0x0000FF, 0x000000, 0x0000FF, 0x000000, 0x0000FF, 0x000000, 0x0000FF, 0x000000, 
  0x000000, 0x0000FF, 0x000000, 0x0000FF, 0x000000, 0x0000FF, 0x000000, 0x0000FF, 
  0x0000FF, 0x000000, 0x0000FF, 0x000000, 0x0000FF, 0x000000, 0x0000FF, 0x000000, 
  0x000000, 0x0000FF, 0x000000, 0x0000FF, 0x000000, 0x0000FF, 0x000000, 0x0000FF, 
  0x0000FF, 0x000000, 0x0000FF, 0x000000, 0x0000FF, 0x000000, 0x0000FF, 0x000000
};

uint32_t static storm_8x8[] = {
  0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x0000FF, 0x0000FF, 0x000000, 
  0x000000, 0x000000, 0x000000, 0x000000, 0x0000FF, 0x0000FF, 0x000000, 0x000000, 
  0x000000, 0x000000, 0x000000, 0x0000FF, 0x0000FF, 0x000000, 0x000000, 0x000000, 
  0x000000, 0x000000, 0x000000, 0x000000, 0x0000FF, 0x0000FF, 0x000000, 0x000000, 
  0x000000, 0x000000, 0x000000, 0x0000FF, 0x0000FF, 0x000000, 0x000000, 0x000000, 
  0x0000FF, 0x000000, 0x0000FF, 0x0000FF, 0x000000, 0x000000, 0x000000, 0x000000, 
  0x0000FF, 0x0000FF, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 
  0x0000FF, 0x0000FF, 0x0000FF, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 
};

uint32_t static snow_8x8[] = {
  0x8080FF, 0x000000, 0x8080FF, 0x000000, 0x000000, 0x8080FF, 0x000000, 0x8080FF, 
  0x000000, 0x8080FF, 0x000000, 0x000000, 0x000000, 0x000000, 0x8080FF, 0x000000, 
  0x8080FF, 0x000000, 0x8080FF, 0x000000, 0x000000, 0x8080FF, 0x000000, 0x8080FF, 
  0x000000, 0x000000, 0x000000, 0x8080FF, 0x8080FF, 0x000000, 0x000000, 0x000000, 
  0x000000, 0x000000, 0x000000, 0x8080FF, 0x8080FF, 0x000000, 0x000000, 0x000000, 
  0x8080FF, 0x000000, 0x8080FF, 0x000000, 0x000000, 0x8080FF, 0x000000, 0x8080FF, 
  0x000000, 0x8080FF, 0x000000, 0x000000, 0x000000, 0x000000, 0x8080FF, 0x000000, 
  0x8080FF, 0x000000, 0x8080FF, 0x000000, 0x000000, 0x8080FF, 0x000000, 0x8080FF, 
};

uint32_t static heart_8x8[] = {
  0x000000, 0xFF0000, 0xFF0000, 0x000000, 0xFF0000, 0xFF0000, 0x000000, 0x000000, 
  0xFF0000, 0x000000, 0x000000, 0xFF0000, 0x000000, 0x000000, 0xFF0000, 0x000000, 
  0xFF0000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0xFF0000, 0x000000, 
  0x000000, 0xFF0000, 0x000000, 0x000000, 0x000000, 0xFF0000, 0x000000, 0x000000, 
  0x000000, 0xFF0000, 0x000000, 0x000000, 0x000000, 0xFF0000, 0x000000, 0x000000, 
  0x000000, 0x000000, 0xFF0000, 0x000000, 0xFF0000, 0x000000, 0x000000, 0x000000, 
  0x000000, 0x000000, 0x000000, 0xFF0000, 0x000000, 0x000000, 0x000000, 0x000000, 
  0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000, 0x000000
};

uint32_t static wind_8x8[] = {
  0x000000, 0x000000, 0x00FFAA, 0x00FFAA, 0x00FFAA, 0x000000, 0x000000, 0x000000,
  0x000000, 0x00FFAA, 0x000000, 0x000000, 0x000000, 0x00FFAA, 0x000000, 0x000000,
  0x00FFAA, 0x00FFAA, 0x00FFAA, 0x00FFAA, 0x00FFAA, 0x00FFAA, 0x00FFAA, 0x000000,
  0x000000, 0x00FFAA, 0x000000, 0x000000, 0x000000, 0x00FFAA, 0x000000, 0x000000,
  0x000000, 0x000000, 0x00FFAA, 0x00FFAA, 0x00FFAA, 0x000000, 0x000000, 0x000000,
  0x000000, 0x000000, 0x000000, 0x00FFAA, 0x000000, 0x000000, 0x000000, 0x000000,
  0x000000, 0x000000, 0x00FFAA, 0x00FFAA, 0x00FFAA, 0x000000, 0x000000, 0x000000,
  0x000000, 0x00FFAA, 0x000000, 0x000000, 0x000000, 0x00FFAA, 0x000000, 0x000000,
};

// Get color565 directly from 24-bit RGB value
// TODO - replace arrays with color565 values!
uint16_t color565(uint32_t rgb) {
  return (((rgb>>16) & 0xF8) << 8) | 
    (((rgb>>8) & 0xFC) << 3) | 
    ((rgb & 0xFF) >> 3);
};

void drawTestBitmap() {
  /*drawBitmap(BITMAP_X, BITMAP_Y, 8, 8, sun_8x8);
  drawBitmap(BITMAP_X+9, BITMAP_Y, 8, 8, cloud_8x8);
  drawBitmap(BITMAP_X+18, BITMAP_Y, 8, 8, rain_8x8);
  drawBitmap(BITMAP_X+27, BITMAP_Y, 8, 8, showers_8x8);
  drawBitmap(BITMAP_X+36, BITMAP_Y, 8, 8, snow_8x8);
  drawBitmap(BITMAP_X+45, BITMAP_Y, 8, 8, storm_8x8);*/
  //drawBitmap(BITMAP_X+58, BITMAP_Y, 12, 20, minion);
}

// Draw one of the available weather icons in the specified space
void drawWeatherIcon(int startx, int starty, int width, int height, uint8_t icon, bool enlarged) {
  switch (icon) {
    case 0:
      drawBitmap(startx, starty, width, height, sun_8x8, enlarged);
      break;
    case 1:
      drawBitmap(startx, starty, width, height, cloud_8x8, enlarged);
      break;
    case 2:
      drawBitmap(startx, starty, width, height, showers_8x8, enlarged);
      break;
    case 3:
      drawBitmap(startx, starty, width, height, rain_8x8, enlarged);
      break;
    case 4:
      drawBitmap(startx, starty, width, height, storm_8x8, enlarged);
      break;
    case 5:
      drawBitmap(startx, starty, width, height, snow_8x8, enlarged);
      break;
        
  }
}

void displayTodaysWeather() {
  drawWeatherIcon(WEATHER_TODAY_X, WEATHER_TODAY_Y, 8, 8, forecast5Days[0], true);
}

void displayTodaysTempRange() {
  dma_display->fillRect(TEMPRANGE_X, TEMPRANGE_Y, TEMPRANGE_WIDTH, TEMPRANGE_HEIGHT, 0);
  dma_display->setTextSize(1);     // size 1 == 8 pixels high
  dma_display->setTextWrap(false); // Don't wrap at end of line - will do ourselves
  dma_display->setTextColor(TEMPRANGE_COLOR);

  dma_display->setCursor(TEMPRANGE_X, TEMPRANGE_Y);   
  dma_display->printf("%3d/%3d C", minTempToday, maxTempToday);
  
  // Draw the degree symbol manually
  dma_display->fillRect(TEMPRANGE_X + 44, TEMPRANGE_Y, 2, 2, TEMPRANGE_COLOR);
}

void displayTodayWind() {
  constexpr int windX = WEATHER_FORECAST_X;
  constexpr int windY = WEATHER_FORECAST_Y + 9;
  constexpr int windW = PANEL_WIDTH - windX;

  dma_display->fillRect(windX, windY, windW, 8, 0);
  drawBitmap(windX, windY, 8, 8, wind_8x8);
  dma_display->setTextSize(1);
  dma_display->setTextWrap(false);
  dma_display->setTextColor(TEMPRANGE_COLOR);
  dma_display->setCursor(windX + 9, windY);
  dma_display->printf("%s%2dk", windTodayDir, windTodayKmph);
}

void displayWeatherForecast() {
  for (int i=1; i<3; i++) {  // 3-day forecast: today + next two days
    drawWeatherIcon(WEATHER_FORECAST_X + 9*(i-1), WEATHER_FORECAST_Y, 8, 8, forecast5Days[i], false);
  }
}

void displayWeatherData() {
  displayTodaysWeather();
  displayTodaysTempRange();
  displayWeatherForecast();
  displayTodayWind();
}

//Source: https://github.com/witnessmenow/LED-Matrix-Display-Examples/blob/master/LED-Matrix-Mario-Display/LED-Matrix-Mario-Display.ino
void drawBitmap(int startx, int starty, int width, int height, uint32_t *bitmap) {
  int counter = 0;
  for (int yy = 0; yy < height; yy++) {
    for (int xx = 0; xx < width; xx++) {
      dma_display->drawPixel(startx+xx, starty+yy, color565(bitmap[counter]));
      counter++;
    }
  }
}

// Draw the bitmap, with an option to enlarge it by a factor of two
void drawBitmap(int startx, int starty, int width, int height, uint32_t *bitmap, bool enlarged) {
  int counter = 0;
  if (enlarged) {
    for (int yy = 0; yy < height; yy++) {
      for (int xx = 0; xx < width; xx++) {
        dma_display->drawPixel(startx+2*xx, starty+2*yy, color565(bitmap[counter]));
        dma_display->drawPixel(startx+2*xx+1, starty+2*yy, color565(bitmap[counter]));
        dma_display->drawPixel(startx+2*xx, starty+2*yy+1, color565(bitmap[counter]));
        dma_display->drawPixel(startx+2*xx+1, starty+2*yy+1, color565(bitmap[counter]));
        counter++;
      }
    }
  }
  else drawBitmap(startx, starty, width, height, bitmap);
}

void drawHeartBeat() {
  if (!heartBeat) {
    dma_display->fillRect(HEARTBEAT_X, HEARTBEAT_Y, 8, 8, 0);
  }
  else {
    drawBitmap(HEARTBEAT_X, HEARTBEAT_Y, 8, 8, heart_8x8);
  }
}

// Return a mapping from wttr weather codes to the internal icons:
// 0 - sun
// 1 - clouds
// 2 - showers
// 3 - rain
// 4 - storm
// 5 - snow
int wttrWeatherCodeMapping(int code) {
  if (code == 113) return 0;
  if (code == 116 || code == 119 || code == 122 || code == 143 || code == 248 || code == 260) return 1;
  if (code == 176 || code == 263 || code == 266 || code == 293 || code == 296 || code == 299 || code == 302 || code == 305 || code == 308) return 2;
  if (code == 281 || code == 284 || code == 311 || code == 314 || code == 317 || code == 320 || code == 353 || code == 356 || code == 359) return 3;
  if (code == 200 || code == 386 || code == 389 || code == 392 || code == 395) return 4;
  if (code == 179 || code == 182 || code == 185 || code == 227 || code == 230 || code == 323 || code == 326 || code == 329 || code == 332 || code == 335 || code == 338 || code == 350 || code == 362 || code == 365 || code == 368 || code == 371 || code == 374 || code == 377) return 5;
  return 0;
}

void copyBoundedLocal(char* dest, size_t destSize, const char* src) {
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

void urlEncodeInPlace(char* dst, size_t dstSize, const char* src) {
  if (dstSize == 0) {
    return;
  }

  size_t out = 0;
  for (size_t i = 0; src[i] != '\0' && out + 1 < dstSize; ++i) {
    char c = src[i];
    if (isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_' || c == '.' || c == '~' || c == ',' ) {
      dst[out++] = c;
      continue;
    }

    if (out + 3 >= dstSize) {
      break;
    }

    snprintf(&dst[out], dstSize - out, "%%%02X", static_cast<unsigned char>(c));
    out += 3;
  }

  dst[out] = '\0';
}

int findRepresentativeHourlyIndex(JsonArray hourly) {
  int idx = 0;
  for (JsonObject h : hourly) {
    int tm = h["time"] | -1;
    if (tm == 1200) {
      return idx;
    }
    idx++;
  }
  return 0;
}

int findNearestHourlyIndex(JsonArray hourly, int targetMinutes) {
  int bestIdx = 0;
  int bestDelta = 24 * 60;
  int idx = 0;

  for (JsonObject h : hourly) {
    int tm = h["time"] | -1;
    if (tm < 0) {
      idx++;
      continue;
    }

    int minutes = (tm / 100) * 60 + (tm % 100);
    int delta = abs(minutes - targetMinutes);
    if (delta < bestDelta) {
      bestDelta = delta;
      bestIdx = idx;
    }
    idx++;
  }

  return bestIdx;
}

void getWeatherData() {
  char url[256];
  char encodedLocation[128];
  DynamicJsonDocument doc(16384);
  bool parsed = false;

  DynamicJsonDocument filterDoc(1024);
  JsonObject filterRoot = filterDoc.to<JsonObject>();
  filterRoot["weather"][0]["mintempC"] = true;
  filterRoot["weather"][0]["maxtempC"] = true;
  filterRoot["weather"][0]["hourly"][0]["time"] = true;
  filterRoot["weather"][0]["hourly"][0]["weatherCode"] = true;
  filterRoot["weather"][0]["hourly"][0]["windspeedKmph"] = true;
  filterRoot["weather"][0]["hourly"][0]["winddir16Point"] = true;
  filterRoot["weather"][1] = filterRoot["weather"][0];
  filterRoot["weather"][2] = filterRoot["weather"][0];

  const RuntimeConfig& cfg = runtimeConfigGet();
  String location = String(cfg.weatherLocation);
  location.trim();
  if (location.length() == 0 && strlen(WEATHER_LOCATION_DEFAULT) > 0) {
    location = WEATHER_LOCATION_DEFAULT;
    location.trim();
  }

  if (location.length() == 0) {
    snprintf(url, sizeof(url), "https://wttr.in/?format=j1");
  } else {
    urlEncodeInPlace(encodedLocation, sizeof(encodedLocation), location.c_str());
    snprintf(url, sizeof(url), "https://wttr.in/%s?format=j1", encodedLocation);
  }

  for (int attempt = 0; attempt < 3 && !parsed; ++attempt) {
    HTTPClient http;
    const char* reqUrl = url;
    if (attempt == 1) {
      reqUrl = "https://wttr.in/?format=j1";
    } else if (attempt == 2) {
      reqUrl = "https://wttr.is/?format=j1";
    }

    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    http.setUserAgent("HUB75-Clock/1.0");
    http.addHeader("Accept", "application/json");
    http.setTimeout(20000);
    http.useHTTP10(true);
    http.begin(reqUrl);

    int httpCode = http.GET();
    if (httpCode <= 0) {
      Serial.printf("wttr HTTP transport error attempt=%d code=%d\n", attempt, httpCode);
      http.end();
      continue;
    }

    if (httpCode != HTTP_CODE_OK) {
      Serial.printf("wttr HTTP code=%d attempt=%d\n", httpCode, attempt);
      http.end();
      continue;
    }

    doc.clear();
    DeserializationError error = deserializeJson(
      doc,
      http.getStream(),
      DeserializationOption::Filter(filterDoc)
    );
    http.end();

    if (!error) {
      parsed = true;
      break;
    }

    Serial.print(F("deserialization failed: "));
    Serial.println(error.f_str());
    Serial.printf("wttr stream parse failed attempt=%d\n", attempt);
  }

  if (!parsed) {
    logStatusMessage("Wea x");
    return;
  }

  JsonArray weather = doc["weather"].as<JsonArray>();
  if (weather.isNull() || weather.size() < 1) {
    logStatusMessage("Wea x");
    return;
  }

  minTempToday = weather[0]["mintempC"] | minTempToday;
  maxTempToday = weather[0]["maxtempC"] | maxTempToday;

  for (int i = 0; i < 5; i++) {
    forecast5Days[i] = 0;
  }

  const size_t daysToUse = weather.size() > 3 ? 3 : weather.size();
  for (size_t i = 0; i < daysToUse; i++) {
    JsonArray hourly = weather[i]["hourly"].as<JsonArray>();
    if (hourly.isNull() || hourly.size() == 0) {
      continue;
    }

    int repIdx = findRepresentativeHourlyIndex(hourly);
    int selectedTime = -1;
    if (i == 0) {
      int targetMinutes = 12 * 60;
      if (getLocalTime(&timeinfo)) {
        targetMinutes = (timeinfo.tm_hour * 60) + timeinfo.tm_min;
      }
      repIdx = findNearestHourlyIndex(hourly, targetMinutes);
      selectedTime = hourly[repIdx]["time"] | -1;
      Serial.printf("Weather dbg: url=%s selected_hourly_time=%d\n", url, selectedTime);
    }

    JsonObject rep = hourly[repIdx];
    int weatherCode = rep["weatherCode"] | 113;
    forecast5Days[i] = wttrWeatherCodeMapping(weatherCode);

    if (i == 0) {
      windTodayKmph = rep["windspeedKmph"] | 0;
      const char* dir = rep["winddir16Point"] | "-";
      copyBoundedLocal(windTodayDir, sizeof(windTodayDir), dir);
    }
  }
}

void getAccuWeatherData() {
  getWeatherData();
}

/* Start of code to get data from openweathermap - based on work by https://github.com/lefty01 
*/
void getOpenWeatherData() { /*
  // sanity check units ...
  // strcmp(units, "standard") ... "metric", or "imperial"
  snprintf(url, 128, "http://api.openweathermap.org/data/2.5/forecast?id=%u&units=%s&appid=%s",
	   loc_id, units, appid);

  
  // Allocate the largest possible document (platform dependent)
  // DynamicJsonDocument doc(ESP.getMaxFreeBlockSize());
  DynamicJsonDocument doc(8192);

  http.useHTTP10(true);
  http.begin(url);
  http.GET();

  DeserializationError error = deserializeJson(doc, http.getStream(),
					       DeserializationOption::Filter(filter));
  if (error) {
    Serial.print(F("deserializeJson() failed: "));
    Serial.println(error.f_str());
    return 1;
  }
  */
}

