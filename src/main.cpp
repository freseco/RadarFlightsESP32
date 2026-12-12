#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include <ESPmDNS.h>

#ifndef RGB_BUILTIN
#define RGB_BUILTIN 48
#endif
#include <time.h>

#include "globals.h"
#include "web_server.h"
#include "display.h"
#include "api.h"
#include "math_utils.h"

TaskHandle_t networkTaskHandle;

void networkTask(void *pvParameters) {
  while (true) {
    if (isAPMode) {
      vTaskDelay(pdMS_TO_TICKS(1000));
      continue;
    }
    
    server.handleClient();
    
    unsigned long now = millis();
    if (now - lastWeatherFetch > 1800000 || lastWeatherFetch == 0) {
      if (WiFi.status() == WL_CONNECTED) {
        fetchOpenMeteoWeather();
      }
      lastWeatherFetch = millis();
    }
    
    if (now - lastFetchTime > fetchInterval || lastFetchTime == 0) {
      if (WiFi.status() == WL_CONNECTED) {
        fetchAirplanes();
      }
      lastFetchTime = millis();
    }
    
    if (now - lastIssFetch > 15000 || lastIssFetch == 0) {
      if (WiFi.status() == WL_CONNECTED) {
        fetchISSLocation();
      }
      lastIssFetch = millis();
    }
    
    if (now - lastSunFetch > 3600000 || lastSunFetch == 0) { // Every 1 hour
      if (WiFi.status() == WL_CONNECTED) {
        fetchSunTimes();
      }
      lastSunFetch = millis();
    }
    
    if (now - lastElectricityFetch > 3600000 || lastElectricityFetch == 0) { // Every 1 hour
      if (WiFi.status() == WL_CONNECTED) {
        bool success = fetchElectricityData();
        if (success && electricity_valid) {
          lastElectricityFetch = millis();
        } else {
          // Si falla, reintenta en 1 minuto en lugar de 1 hora
          unsigned long offset = 3600000 - 60000;
          if (millis() > offset) {
            lastElectricityFetch = millis() - offset;
          } else {
            lastElectricityFetch = 1;
          }
        }
      } else {
        lastElectricityFetch = millis();
      }
    }

    if (now - lastIssPassFetch > 1800000 || lastIssPassFetch == 0) { // Every 30 min
      if (WiFi.status() == WL_CONNECTED) {
        fetchISSPass();
      }
      lastIssPassFetch = millis();
    }

    if (now - lastForecastFetch > 3600000 || lastForecastFetch == 0) { // Every 1h
      if (WiFi.status() == WL_CONNECTED) {
        fetchForecast();
      }
    }

    if (now - lastRainRadarFetch > 300000 || lastRainRadarFetch == 0) { // Every 5 min
      if (WiFi.status() == WL_CONNECTED) {
        fetchRainViewerPath();
      }
    }

    if (now - lastAqiFetch > 1800000 || lastAqiFetch == 0) { // Every 30 min
      if (WiFi.status() == WL_CONNECTED) {
        fetchAirQuality();
      }
      lastAqiFetch = millis();
    }
    
    if (now - lastCryptoFetch > 900000 || lastCryptoFetch == 0) { // Every 15 min
      if (WiFi.status() == WL_CONNECTED) {
        fetchCryptoData();
      }
      // lastCryptoFetch is updated inside fetchCryptoData to avoid skipping on failure.
    }
    
    vTaskDelay(pdMS_TO_TICKS(10)); // Yield para el Watchdog y otras tareas RTOS
  }
}

// Map IANA timezone names (ip-api "timezone") to POSIX TZ strings that include DST rules.
// Returns nullptr when unknown.
static const char* posixFromIana(const char* iana) {
  struct TzMap { const char* iana; const char* posix; };
  static const TzMap tzMap[] = {
    {"Europe/Madrid", "CET-1CEST,M3.5.0,M10.5.0/3"},
    {"Africa/Ceuta", "CET-1CEST,M3.5.0,M10.5.0/3"},
    {"Atlantic/Canary", "WET0WEST,M3.5.0/1,M10.5.0"},
    {"Europe/Lisbon", "WET0WEST,M3.5.0/1,M10.5.0"},
    {"Europe/London", "GMT0BST,M3.5.0/1,M10.5.0"},
    {"Europe/Dublin", "GMT0BST,M3.5.0/1,M10.5.0"},
    {"Europe/Paris", "CET-1CEST,M3.5.0,M10.5.0/3"},
    {"Europe/Berlin", "CET-1CEST,M3.5.0,M10.5.0/3"},
    {"Europe/Amsterdam", "CET-1CEST,M3.5.0,M10.5.0/3"},
    {"Europe/Brussels", "CET-1CEST,M3.5.0,M10.5.0/3"},
    {"Europe/Rome", "CET-1CEST,M3.5.0,M10.5.0/3"},
    {"Europe/Zurich", "CET-1CEST,M3.5.0,M10.5.0/3"},
    {"Europe/Athens", "EET-2EEST,M3.5.0/3,M10.5.0/4"},
    {"Europe/Moscow", "MSK-3"},
    {"Asia/Kolkata", "IST-5:30"},
    {"Asia/Tokyo", "JST-9"},
    {"Australia/Sydney", "AEST-10AEDT,M10.1.0,M4.1.0/3"},
    {"Pacific/Auckland", "NZST-12NZDT,M9.5.0,M4.1.0/3"},
    {"America/New_York", "EST5EDT,M3.2.0,M11.1.0"},
    {"America/Chicago", "CST6CDT,M3.2.0,M11.1.0"},
    {"America/Denver", "MST7MDT,M3.2.0,M11.1.0"},
    {"America/Los_Angeles", "PST8PDT,M3.2.0,M11.1.0"},
  };
  for (const auto& e : tzMap) {
    if (strcmp(e.iana, iana) == 0) return e.posix;
  }
  return nullptr;
}


void setup() {
  Serial.begin(115200);
  delay(1000); 
  
  
  dataMutex = xSemaphoreCreateMutex();

  tft.init();
  tft.setRotation(0);
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);

  // Leer opciones de NVS
  preferences.begin("radar", false);
  
  // Reseteo de fábrica con botón BOOT (pin 0 en ESP32-S3)
  pinMode(0, INPUT_PULLUP);
  if (digitalRead(0) == LOW) {
    tft.fillScreen(TFT_BLACK);
    tft.drawString("Borrando memoria...", centerX, centerY);
    preferences.clear();
    delay(2000);
    ESP.restart();
  }

  pref_ssid = preferences.getString("ssid", "");
  pref_pass = preferences.getString("pass", "");
  pref_lat = preferences.getFloat("lat", 40.4722);
  pref_lon = preferences.getFloat("lon", -3.5609);
  pref_rad = preferences.getFloat("rad", 20.0);
  pref_max_planes = preferences.getInt("maxp", 15);
  pref_color = preferences.getString("color", "orange");
  pref_geoip = preferences.getBool("geoip", false);
  pref_airport_id = preferences.getString("airport_id", "MAD");
  pref_country = preferences.getString("country", "Spain");
  pref_lang = preferences.getString("lang", "es");
  pref_units = preferences.getString("units", "m");
  pref_offset = preferences.getLong("offset", 3600); // Default to UTC+1
  pref_dst = preferences.getBool("dst", true); // Default to DST ON for summer
  pref_tz = preferences.getString("tz", "CET-1CEST,M3.5.0,M10.5.0/3"); // POSIX timezone
  pref_ghost_mins = preferences.getInt("ghost", 10);
  pref_ghost_speed = preferences.getInt("ghost_speed", 150);
  pref_ghost_trail = preferences.getInt("ghost_trail", 100);
  pref_aemet_key = preferences.getString("aemet_key", "");
  pref_idema     = preferences.getString("aemet_idema", "");
  pref_n2yo_key  = preferences.getString("n2yo_key", "");
  pref_os_user   = preferences.getString("os_user", "");
  pref_os_pass   = preferences.getString("os_pass", "");
  pref_show_radar = preferences.getBool("sh_radar", true);
  pref_show_time = preferences.getBool("sh_time", true);
  pref_show_weather = preferences.getBool("sh_wea", true);
  pref_show_moon = preferences.getBool("sh_moon", true);
  pref_show_horizon = preferences.getBool("sh_horiz", true);
  pref_show_iss = preferences.getBool("sh_iss", true);
  pref_show_sun = preferences.getBool("sh_sun", true);
  pref_show_zodiac = preferences.getBool("sh_zodiac", true);
  pref_show_electricity = preferences.getBool("sh_elec", true);
  pref_show_elec_clock = preferences.getBool("sh_eclock", true);
  pref_show_aqi = preferences.getBool("sh_aqi", true);
  pref_show_crypto = preferences.getBool("sh_crypto", true);
  pref_show_casio = preferences.getBool("sh_casio", true);
  pref_show_rain_radar = preferences.getBool("sh_rrain", true);
  pref_crypto_coin = preferences.getString("crypto_coin", "BTCUSDT");
  pref_crypto_period = preferences.getString("crypto_period", "1d");
  
  pref_screen_time_s = preferences.getInt("screen_time", 30);
  pref_radar_time_s = preferences.getInt("radar_time", 30);

  configTzTime(pref_tz.c_str(), "pool.ntp.org", "time.nist.gov");

  spr.createSprite(240, 240);
  
  if (pref_ssid == "") {
    isAPMode = true;
    drawSplashScreen("Sin config. Iniciando AP...", tft.color565(255, 150, 0));
    delay(1500);
  } else {
    drawSplashScreen("Conectando WiFi...", TFT_YELLOW);
    WiFi.begin(pref_ssid.c_str(), pref_pass.c_str());
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) { // 10 segundos max
      delay(500);
      Serial.print(".");
      attempts++;
    }
    if (WiFi.status() != WL_CONNECTED) {
      isAPMode = true;
      drawSplashScreen("Fallo WiFi. Iniciando AP...", TFT_RED);
      delay(1500);
    } else {
      drawSplashScreen("WiFi OK", TFT_GREEN);
      delay(1000);
    }
  }

  if (isAPMode) {
    WiFi.mode(WIFI_AP);
    WiFi.softAPConfig(IPAddress(1, 2, 3, 4), IPAddress(1, 2, 3, 4), IPAddress(255, 255, 255, 0));
    WiFi.softAP("ESP32-Radar");
    dnsServer.start(53, "*", WiFi.softAPIP()); // Captive portal DNS intercept
    
    tft.fillScreen(TFT_BLACK);
    tft.setTextColor(tft.color565(0, 200, 255), TFT_BLACK);
    tft.drawString("MODO CONFIGURACION", centerX, 50);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString("Unete a la red WiFi:", centerX, 90);
    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.drawString("ESP32-Radar", centerX, 120);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString("Y abre en el navegador:", centerX, 150);
    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.drawString("http://1.2.3.4", centerX, 180);
  } else {
    Serial.println("\nWiFi conectado! IP: " + WiFi.localIP().toString());
    
    // Obtener coordenadas por IP si está habilitado
    if (pref_geoip) {
      tft.fillScreen(TFT_BLACK);
      tft.setTextColor(TFT_WHITE, TFT_BLACK);
      tft.drawString("Localizando por IP...", centerX, centerY);
      
      HTTPClient httpGeo;
      httpGeo.begin("http://ip-api.com/json/?fields=status,lat,lon,country,offset,timezone");
      int code = httpGeo.GET();
      if (code == HTTP_CODE_OK) {
        String payload = httpGeo.getString();
        JsonDocument geoDoc;
        if (!deserializeJson(geoDoc, payload)) {
          if (geoDoc["status"] == "success") {
            pref_lat = geoDoc["lat"];
            pref_lon = geoDoc["lon"];
            if (geoDoc["country"]) pref_country = geoDoc["country"].as<String>();
            long fetchedOffset = 0;
            if (geoDoc["offset"]) {
                fetchedOffset = geoDoc["offset"].as<long>();
                pref_offset = fetchedOffset;
                pref_dst = false; 
            }
            preferences.putFloat("lat", pref_lat);
            preferences.putFloat("lon", pref_lon);
            preferences.putString("country", pref_country);
            preferences.putLong("offset", pref_offset);
            preferences.putBool("dst", pref_dst);
            
            // Build POSIX TZ string from fetched offset
            int hrs = fetchedOffset / 3600;
            // Note: POSIX TZ uses inverted sign (UTC-N means ahead of UTC)
            char tzBuf[64];
            snprintf(tzBuf, sizeof(tzBuf), "<%+03d>%d", hrs, -hrs); // fixed-offset fallback (no DST)
            // Prefer a real POSIX rule (with DST) from the IANA zone; fixed offset only if unknown
            const char* mappedTz = posixFromIana(geoDoc["timezone"] | "");
            pref_tz = mappedTz ? String(mappedTz) : String(tzBuf);
            preferences.putString("tz", pref_tz);
            configTzTime(pref_tz.c_str(), "pool.ntp.org", "time.nist.gov");
            
            Serial.printf("GeoIP: %.4f, %.4f, %s, Offset: %ld\n", pref_lat, pref_lon, pref_country.c_str(), pref_offset);
          }
        }
      }
      httpGeo.end();
    }
    
    drawRadarUI();
    spr.pushSprite(0, 0);
  }
  
  if (MDNS.begin("radar")) {
    MDNS.addService("http", "tcp", 80);
    Serial.println("MDNS responder started. Accede en: http://radar.local");
  }
  setupWebServer();
  
  xTaskCreatePinnedToCore(
    networkTask,
    "NetworkTask",
    10000,
    NULL,
    1,
    &networkTaskHandle,
    0 // Core 0
  );
  
  if (!pref_show_radar) {
    currentState = (DisplayState)(STATE_MAX - 1);
    nextState();
  }
}

void nextState() {
  for (int i = 0; i < STATE_MAX; i++) {
    int next = (currentState + 1) % STATE_MAX;
    currentState = (DisplayState)next;
    
    bool enabled = false;
    if (currentState == STATE_RADAR && pref_show_radar) enabled = true;
    else if (currentState == STATE_TIME && pref_show_time) enabled = true;
    else if (currentState == STATE_WEATHER && pref_show_weather) enabled = true;
    else if (currentState == STATE_RAIN_RADAR && pref_show_rain_radar) enabled = true;
    else if (currentState == STATE_MOON && pref_show_moon) {
      enabled = true;
      struct tm timeinfo;
      if (getLocalTime(&timeinfo)) {
        float sun_angle = 180.0 + (sun_progress * 360.0);
        if (sun_angle > 360.0) sun_angle -= 360.0;
        float moon_fraction = getMoonPhaseFraction(timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday);
        float moon_angle = sun_angle - (moon_fraction * 360.0);
        if (moon_angle < 0.0) moon_angle += 360.0;
        // Moon is visible if its angle is on the top half (180 to 360 degrees)
        if (moon_angle < 180.0 || moon_angle > 360.0) {
          enabled = false;
        }
      }
    }
    else if (currentState == STATE_HORIZON && pref_show_horizon) enabled = true;
    else if (currentState == STATE_ISS && pref_show_iss) enabled = true;
    else if (currentState == STATE_SUN && pref_show_sun) enabled = true;
    else if (currentState == STATE_ZODIAC && pref_show_zodiac) enabled = true;
    else if (currentState == STATE_ELECTRICITY && pref_show_electricity && electricity_valid) enabled = true;
    else if (currentState == STATE_ELEC_CLOCK && pref_show_elec_clock && electricity_valid) enabled = true;
    else if (currentState == STATE_AIR_QUALITY && pref_show_aqi) enabled = true;
    else if (currentState == STATE_CRYPTO && pref_show_crypto) enabled = true;
    else if (currentState == STATE_CASIO && pref_show_casio) enabled = true;
    
    if (enabled) {
      if (currentState == STATE_TIME) {
        if (pref_clock_mode == 0) {
          timeDisplayMode = (timeDisplayMode + 1) % 3;
        } else {
          timeDisplayMode = pref_clock_mode - 1;
        }
      }
      return;
    }
  }
  currentState = STATE_RADAR; // Fallback
}

// Set LED color with cache and refresh
void setLED(uint8_t r, uint8_t g, uint8_t b) {
  static uint8_t last_r = 255, last_g = 255, last_b = 255;
  static uint32_t last_update = 0;
  if (r != last_r || g != last_g || b != last_b || millis() - last_update > 200) {
    neopixelWrite(21, r, g, b);
    last_r = r; last_g = g; last_b = b;
    last_update = millis();
  }
}

void loop() {
  if (isAPMode) {
    server.handleClient();
    dnsServer.processNextRequest();
    return; // No ejecutamos el radar si estamos configurando
  }
  
  if (WiFi.status() != WL_CONNECTED) {
    tft.fillScreen(TFT_BLACK);
    tft.setTextColor(TFT_RED, TFT_BLACK);
    tft.setTextDatum(MC_DATUM);
    tft.drawString("Sin Conexion WiFi", centerX, centerY - 20);
    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.drawString("Iniciando AP...", centerX, centerY + 20);
    delay(2000);
    
    isAPMode = true;
    WiFi.disconnect();
    WiFi.mode(WIFI_AP);
    WiFi.softAPConfig(IPAddress(1, 2, 3, 4), IPAddress(1, 2, 3, 4), IPAddress(255, 255, 255, 0));
    WiFi.softAP("ESP32-Radar");
    dnsServer.start(53, "*", WiFi.softAPIP());
    
    tft.fillScreen(TFT_BLACK);
    tft.setTextColor(tft.color565(0, 200, 255), TFT_BLACK);
    tft.drawString("MODO CONFIGURACION", centerX, 50);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString("Unete a la red WiFi:", centerX, 90);
    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.drawString("ESP32-Radar", centerX, 120);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString("Y abre en el navegador:", centerX, 150);
    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.drawString("http://1.2.3.4", centerX, 180);
    return;
  }
  
  unsigned long now = millis();
  
  // Manejo del botón BOOT para cambiar de pantalla manualmente
  static unsigned long lastBtnPress = 0;
  if (digitalRead(0) == LOW) {
    if (now - lastBtnPress > 500) { // 500ms debounce
      lastBtnPress = now;
      
      nextState();
      
      stateStartTime = now;
      spr.fillSprite(TFT_BLACK);
      lastDrawTime = 0; // Forzar dibujado inmediato
    }
  }
  
  // State Machine Logic
  struct tm timeinfo = {0};
  bool timeValid = getLocalTime(&timeinfo, 10);
  
  if (currentState == STATE_RADAR) {
    if (now - stateStartTime >= (pref_radar_time_s * 1000UL)) {
      nextState();
      stateStartTime = now;
      spr.fillSprite(TFT_BLACK);
      lastDrawTime = 0;
    }
  } else {
    if (now - stateStartTime >= (pref_screen_time_s * 1000UL)) {
      nextState();
      stateStartTime = now;
      spr.fillSprite(TFT_BLACK);
      lastDrawTime = 0;
    }
  }


  // ── Ghost Plane: solo en pantalla RADAR, 10 s antes del cambio ───────────
  if (currentState == STATE_RADAR) {
    unsigned long radarMs    = pref_radar_time_s * 1000UL;
    unsigned long timeInState = now - stateStartTime;
    bool tenSecsLeft = (radarMs > 10000UL) && (timeInState >= radarMs - 10000UL);

    if (pref_ghost_mins > 0
        && now - lastGhostSpawnTime > (pref_ghost_mins * 60000UL)
        && !ghostActive
        && tenSecsLeft) {
      lastGhostSpawnTime = now;
      ghostActive = true;
      ghostTrail.clear();
      ghostTrailEndTime = 0;

      int side = random(2);
      float speed = (float)pref_ghost_speed;
      float startX, startY, endX, endY;

      if (side == 0) { startX = -40; startY = random(40, 200); endX = 280;  endY = random(40, 200); }
      else           { startX = 280; startY = random(40, 200); endX = -40;  endY = random(40, 200); }

      ghostX = startX; ghostY = startY;
      float dx = endX - startX;
      float dy = endY - startY;
      float mag = sqrt(dx * dx + dy * dy);
      ghostVx = (dx / mag) * speed;
      ghostVy = (dy / mag) * speed;
    }
  }
  // ─────────────────────────────────────────────────────────────────────────

  if (currentState == STATE_TIME) {
    if (now - lastDrawTime > 50) {
      if (timeDisplayMode == 0) drawTimeUI(&timeinfo);
      else if (timeDisplayMode == 1) drawAnalogTimeUI(&timeinfo);
      else drawAnalog24hTimeUI(&timeinfo);
      spr.pushSprite(0, 0);
      lastDrawTime = now;
    }
    return;
  } else if (currentState == STATE_WEATHER) {
    if (now - lastDrawTime > 50) {
      drawWeatherUI(&timeinfo);
      spr.pushSprite(0, 0);
      lastDrawTime = now;
    }
    return;
  } else if (currentState == STATE_RAIN_RADAR) {
    if (now - lastDrawTime > 2000) {
      drawRainRadarUI(&timeinfo);
      spr.pushSprite(0, 0);
      lastDrawTime = now;
    }
    return;
  } else if (currentState == STATE_MOON) {
    if (now - lastDrawTime > 80) {
      drawMoonUI(&timeinfo);
      spr.pushSprite(0, 0);
      lastDrawTime = now;
    }
    return;
  } else if (currentState == STATE_HORIZON) {
    if (now - lastDrawTime > 100) {
      drawArtificialHorizon();
      spr.pushSprite(0, 0);
      lastDrawTime = now;
    }
    return;
  } else if (currentState == STATE_ISS) {
    if (now - lastDrawTime > 1000) {
      drawISS();
      spr.pushSprite(0, 0);
      lastDrawTime = now;
    }
    return;
  } else if (currentState == STATE_SUN) {
    if (now - lastDrawTime > 1000) {
      drawSunArc(&timeinfo);
      spr.pushSprite(0, 0);
      lastDrawTime = now;
    }
    return;
  } else if (currentState == STATE_ZODIAC) {
    if (now - lastDrawTime > 100) {
      drawZodiacUI(&timeinfo);
      spr.pushSprite(0, 0);
      lastDrawTime = now;
    }
    return;
  } else if (currentState == STATE_ELECTRICITY) {
    if (!electricity_valid) {
      nextState();
      return;
    }
    if (now - lastDrawTime > 1000) {
      drawElectricityUI(&timeinfo);
      spr.pushSprite(0, 0);
      lastDrawTime = now;
    }
    return;
  } else if (currentState == STATE_ELEC_CLOCK) {
    if (!electricity_valid) {
      nextState();
      return;
    }
    if (now - lastDrawTime > 250) {
      drawElecClockUI(&timeinfo);
      spr.pushSprite(0, 0);
      lastDrawTime = now;
    }
    return;
  } else if (currentState == STATE_AIR_QUALITY) {
    if (now - lastDrawTime > 5000) {
      drawAirQualityUI();
      spr.pushSprite(0, 0);
      lastDrawTime = now;
    }
    return;
  } else if (currentState == STATE_CRYPTO) {
    if (now - lastDrawTime > 1000) {
      drawCryptoUI();
      spr.pushSprite(0, 0);
      lastDrawTime = now;
    }
    return;
  } else if (currentState == STATE_CASIO) {
    if (now - lastDrawTime > 250) {
      drawCasioUI(&timeinfo);
      spr.pushSprite(0, 0);
      lastDrawTime = now;
    }
    return;

  }

  
  if (pref_airport_id != "" && !pref_geoip) {
    if (!airportShownInitially) {
      showingAirport = true;
      airportDisplayStartTime = now;
      lastAirportShowTime = now;
      airportShownInitially = true;
    }
    
    if (!showingAirport && (now - lastAirportShowTime >= 180000)) { // 3 minutos
      showingAirport = true;
      airportDisplayStartTime = now;
      lastAirportShowTime = now;
    }
    
    if (showingAirport && (now - airportDisplayStartTime >= 3000)) { // 3 segundos
      showingAirport = false;
    }
  } else {
    showingAirport = false;
  }

  if (zoomAnimState > 0) {
    animateZoom(zoomAnimState == 1);
    zoomAnimState = 0;
    lastDrawTime = now; // Prevent immediate redraw skipping the final frame
  }
  
  unsigned long currentDrawInterval = (ghostActive || !ghostTrail.empty()) ? 25 : drawInterval;

  if (now - lastDrawTime > currentDrawInterval) {
    float dt = (lastDrawTime == 0) ? 0.0 : (now - lastDrawTime) / 1000.0;

    // Actualizar posición del ghost (radar)
    if (ghostActive) {
      ghostX += ghostVx * dt;
      ghostY += ghostVy * dt;
      if (ghostTrail.empty() || hypot(ghostX - ghostTrail.back().x, ghostY - ghostTrail.back().y) > 4.0)
        ghostTrail.push_back({ghostX, ghostY});
      if ((int)ghostTrail.size() > pref_ghost_trail) {
        int idx = random(ghostTrail.size() - 1);
        ghostTrail.erase(ghostTrail.begin() + idx);
      }
      if (ghostX < -50 || ghostX > 290 || ghostY < -50 || ghostY > 290)
        ghostActive = false;
    } else if (!ghostTrail.empty()) {
      if (random(100) < 50) {
        int idx = random(ghostTrail.size());
        ghostTrail.erase(ghostTrail.begin() + idx);
      }
    }
    
    for (int i = 0; i < planes.size(); i++) {

       if (planes[i].velocity > 0) {
         float distMovedKm = (planes[i].velocity * dt) / 3600.0;
         float dy = distMovedKm * cos(planes[i].heading * M_PI / 180.0);
         float dx = distMovedKm * sin(planes[i].heading * M_PI / 180.0);
         
         planes[i].lat += dy / 111.32;
         planes[i].lon += dx / (111.32 * cos(planes[i].lat * M_PI / 180.0));
         
         if (planes[i].verticalRate != 0) {
           planes[i].altitude += planes[i].verticalRate * dt;
         }
         
         calculatePolar(planes[i]);
       }
    }
    
    drawRadarUI(); 
    drawPlanes();
    
    if (showingAirport) {
      String name = getAirportName(pref_airport_id);
      spr.setTextSize(3);
      int tWidth = spr.textWidth(name);
      int bWidth = tWidth + 30; // padding
      if (bWidth > 240) bWidth = 240;
      spr.fillRoundRect(centerX - bWidth/2, centerY - 25, bWidth, 50, 10, spr.color565(20, 20, 20));
      spr.drawRoundRect(centerX - bWidth/2, centerY - 25, bWidth, 50, 10, spr.color565(100, 100, 100));
      spr.setTextDatum(MC_DATUM);
      spr.setTextColor(TFT_WHITE);
      spr.drawString(name, centerX, centerY);
      spr.setTextSize(1);
    }
    
    drawGhostPlane();

    spr.pushSprite(0, 0); 
    
    lastDrawTime = now;
  }

  // Control WS2812 RGB LED on GPIO 21 (ESP32-S3-Zero)
  // Check Zenith
  bool zenith_blink = false;
  bool zenith_solid = false;
  if (timeValid && solarNoonTimeStr != "--:--") {
    int now_mins = timeinfo.tm_hour * 60 + timeinfo.tm_min;
    int noon_mins = solarNoonTimeStr.substring(0, 2).toInt() * 60 + solarNoonTimeStr.substring(3, 5).toInt();
    if (now_mins == noon_mins) {
      zenith_solid = true;
    } else if (abs(now_mins - noon_mins) <= 5) {
      zenith_blink = true;
    }
  }

  // 1. Check if ISS is currently visible
  bool iss_visible = false;
  if (iss_next_pass_time > 0 && iss_next_pass_duration > 0) {
    struct tm now_tm;
    if (getLocalTime(&now_tm, 10)) {
      time_t local_unix = mktime(&now_tm);
      time_t now_utc    = local_unix; // mktime() already honours the POSIX TZ -> UTC epoch
      if (now_utc >= iss_next_pass_time && now_utc <= (iss_next_pass_time + iss_next_pass_duration)) {
        iss_visible = true;
      }
    }
  }

  if (iss_visible) {
    // ISS Visible: Parpadeo amarillo
    if ((now / 500) % 2 == 0) {
      setLED(100, 100, 0); // Amarillo (brillo moderado)
    } else {
      setLED(0, 0, 0);
    }
  } else if (zenith_solid) {
    // Zenith: Fijo naranja/dorado
    setLED(255, 140, 0);
  } else if (zenith_blink) {
    // Zenith: Parpadeo naranja/dorado
    if ((now / 500) % 2 == 0) {
      setLED(255, 140, 0); // Naranja dorado
    } else {
      setLED(0, 0, 0);
    }
  } else if (ledGreenUntil > now) {
    // Aterrizaje: Verde
    setLED(0, 255, 0); 
  } else if (ledRedUntil > now) {
    // Nuevo avión: Rojo
    setLED(255, 0, 0); 
  } else if ((currentState == STATE_ELECTRICITY || currentState == STATE_ELEC_CLOCK) && timeValid && electricity_valid) {
    int cur_h = timeinfo.tm_hour;
    float p_min = 999.0;
    float p_max = -999.0;
    for (int i=0; i<24; i++) {
      if (electricity_prices[i] < p_min) p_min = electricity_prices[i];
      if (electricity_prices[i] > p_max) p_max = electricity_prices[i];
    }
    if (p_max == p_min) p_max = p_min + 0.01;
    float norm = (electricity_prices[cur_h] - p_min) / (p_max - p_min);
    
    if (norm < 0) norm = 0;
    if (norm > 1) norm = 1;
    uint8_t r = 0, g = 0, b = 0;
    if (norm < 0.5) {
      r = norm * 2.0 * 255.0;
      g = 255;
    } else {
      r = 255;
      g = (1.0 - norm) * 2.0 * 255.0;
    }
    
    setLED(r, g, b);
  } else if (currentState == STATE_CRYPTO) {
    if (crypto_change_pct.startsWith("+")) {
      setLED(0, 255, 0); // Verde
    } else if (crypto_change_pct.startsWith("-")) {
      setLED(255, 0, 0); // Rojo
    } else {
      setLED(255, 255, 255); // Blanco si no hay cambio o error
    }
  } else {
    // Apagado
    setLED(0, 0, 0); 
  }
}