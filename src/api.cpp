#include "api.h"

static String os_bearer_token = "";
static unsigned long os_token_expiry = 0;

void refreshOpenSkyTokenIfNeeded() {
  if (pref_os_user == "" || pref_os_pass == "") {
    os_bearer_token = "";
    return;
  }
  
  if (os_bearer_token != "" && millis() < os_token_expiry) {
    return; // Token still valid
  }
  
  Serial.println("Obteniendo Bearer token de OpenSky...");
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  
  http.begin(client, "https://auth.opensky-network.org/auth/realms/opensky-network/protocol/openid-connect/token");
  http.addHeader("Content-Type", "application/x-www-form-urlencoded");
  http.setTimeout(10000);
  
  String payload = "grant_type=client_credentials&client_id=" + pref_os_user + "&client_secret=" + pref_os_pass;
  int httpCode = http.POST(payload);
  
  if (httpCode == HTTP_CODE_OK) {
    String resp = http.getString();
    JsonDocument doc;
    if (!deserializeJson(doc, resp)) {
      os_bearer_token = doc["access_token"].as<String>();
      long expires_in = doc["expires_in"].as<long>(); // usually 1800 (30 min)
      if (expires_in == 0) expires_in = 1800;
      // Refresh 60 seconds before it expires
      os_token_expiry = millis() + (expires_in - 60) * 1000UL;
      Serial.println("Token obtenido exitosamente.");
    }
  } else {
    Serial.printf("Error obteniendo token: %d\n", httpCode);
    os_bearer_token = "";
  }
  http.end();
}

void fetchAirplanes() {
  Serial.println("Buscando aviones (ADSB.fi)...");

  // ADSB.fi usa radio en millas náuticas (1 nm = 1.852 km)
  float radiusNm = pref_rad / 1.852f;

  String url = "https://opendata.adsb.fi/api/v2/lat/" + String(pref_lat, 4)
             + "/lon/" + String(pref_lon, 4)
             + "/dist/" + String((int)radiusNm);
  Serial.print("URL: "); Serial.println(url);

  WiFiClientSecure client;
  client.setInsecure();

  HTTPClient http;
  http.begin(client, url);
  http.setTimeout(10000);
  http.setUserAgent("RadarFlightsESP32/1.0");
  int httpCode = http.GET();

  Serial.printf("HTTP Code: %d\n", httpCode);

  if (httpCode > 0) {
    if (httpCode == HTTP_CODE_OK) {
      apiErrorMsg = "";
      String payload = http.getString();
      Serial.printf("Payload: %d bytes\n", payload.length());

      // Filtro: sólo conservamos los 7 campos que usamos por avión
      JsonDocument filter;
      JsonObject acFilter = filter["aircraft"].add<JsonObject>();
      acFilter["flight"]    = true;
      acFilter["lat"]       = true;
      acFilter["lon"]       = true;
      acFilter["alt_baro"]  = true;
      acFilter["gs"]        = true;
      acFilter["baro_rate"] = true;
      acFilter["track"]     = true;

      JsonDocument doc;
      DeserializationError error = deserializeJson(doc, payload, DeserializationOption::Filter(filter));

      if (!error) {
        std::vector<Airplane> newPlanes;
        JsonArray aircraft = doc["aircraft"];

        if (aircraft.isNull() || aircraft.size() == 0) {
          Serial.println("Sin aviones en zona.");
        } else {
          Serial.printf("Aircraft en JSON: %d\n", aircraft.size());
          int count = 0;
          int skipped_ground = 0;
          for (JsonObject ac : aircraft) {
            // Descartar los que están en tierra: alt_baro puede ser el string "ground"
            JsonVariant altVar = ac["alt_baro"];
            if (altVar.is<const char*>()) { skipped_ground++; continue; }
            float alt_ft = altVar.as<float>();
            if (alt_ft <= 0) { skipped_ground++; continue; }

            float lat = ac["lat"] | 0.0f;
            float lon = ac["lon"] | 0.0f;
            if (lat == 0.0f && lon == 0.0f) continue;

            Airplane p;
            const char* cs = ac["flight"];
            p.callsign = cs ? String(cs) : "";
            p.callsign.trim();
            p.lat      = lat;
            p.lon      = lon;
            p.altitude = alt_ft / 3.28084f;          // pies → metros
            p.velocity = (ac["gs"] | 0.0f) * 1.852f; // nudos → km/h
            p.verticalRate = (ac["baro_rate"] | 0.0f) * 0.00508f; // pies/min -> m/s
            p.heading  = ac["track"] | 0.0f;
            p.category = 0;

            Serial.printf("  Avion: %s lat=%.3f lon=%.3f alt=%.0fm\n",
                          p.callsign.c_str(), p.lat, p.lon, p.altitude);

            calculatePolar(p);
            newPlanes.push_back(p);
            count++;
            if (count >= pref_max_planes) break;
          }
          Serial.printf("En tierra: %d, En vuelo validos: %d\n", skipped_ground, count);

          if (dataMutex != NULL) {
            xSemaphoreTake(dataMutex, portMAX_DELAY);

            // Aterrizó / salió de zona
            for (auto& oldPlane : planes) {
              bool found = false;
              for (auto& newPlane : newPlanes) {
                if (oldPlane.callsign == newPlane.callsign && oldPlane.callsign != "") { found = true; break; }
              }
              if (!found) {
                ledGreenUntil = millis() + 2000;
                if (oldPlane.distanceKm <= pref_rad) {
                  if (oldPlane.landedTime == 0) {
                    oldPlane.landedTime = millis();
                  }
                  if (millis() - oldPlane.landedTime < 6000) {
                    newPlanes.push_back(oldPlane);
                  }
                }
              }
            }
            // Nuevo avión en zona
            if (planes.size() > 0) {
              for (auto& newPlane : newPlanes) {
                bool found = false;
                for (auto& oldPlane : planes) {
                  if (oldPlane.callsign == newPlane.callsign && newPlane.callsign != "") { found = true; break; }
                }
                if (!found) ledRedUntil = millis() + 2000;
              }
            }

            planes = newPlanes;
            xSemaphoreGive(dataMutex);
          }
        }
      } else {
        Serial.print("Error JSON: "); Serial.println(error.c_str());
        apiErrorMsg = "ERROR AL LEER JSON";
        addErrorLog("JSON Error: " + String(error.c_str()));
      }

    } else {
      apiErrorMsg = "ERROR API ADSB.fi: " + String(httpCode);
      addErrorLog("ADSB.fi HTTP: " + String(httpCode));
      Serial.printf("ADSB.fi HTTP error: %d\n", httpCode);
    }
  } else {
    apiErrorMsg = "ERROR CONEXION API";
    addErrorLog("Conn Error: " + http.errorToString(httpCode));
  }
  http.end();
}





void fetchOpenMeteoWeather() {
  Serial.println("Consultando Open-Meteo para lat " + String(pref_lat, 4) + " lon " + String(pref_lon, 4));
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  
  String url = "https://api.open-meteo.com/v1/forecast?latitude=" + String(pref_lat, 4) + "&longitude=" + String(pref_lon, 4) + "&current=temperature_2m,relative_humidity_2m,precipitation,weather_code,wind_speed_10m,wind_direction_10m,wind_gusts_10m,surface_pressure,visibility,cloud_cover,is_day";
  http.begin(client, url);
  
  int code = http.GET();
  if (code == 200) {
    String payload = http.getString();
    JsonDocument wdoc;
    DeserializationError err = deserializeJson(wdoc, payload);
    if (!err) {
      if (wdoc.containsKey("current")) {
        JsonObject current = wdoc["current"];
        WeatherData newWeather;
        newWeather.ta = current["temperature_2m"].as<float>();
        newWeather.hr = current["relative_humidity_2m"].as<float>();
        newWeather.prec = current["precipitation"].as<float>();
        newWeather.vv = current["wind_speed_10m"].as<float>();
        newWeather.dv = current["wind_direction_10m"].as<float>();
        newWeather.weather_code = current["weather_code"].as<int>();
        newWeather.is_day = current["is_day"].as<int>();
        newWeather.gust = current["wind_gusts_10m"].is<float>() ? current["wind_gusts_10m"].as<float>() : (newWeather.vv * 1.35f);
        newWeather.pressure = current["surface_pressure"].is<float>() ? current["surface_pressure"].as<float>() : 1013.2f;
        float vMeters = current["visibility"].is<float>() ? current["visibility"].as<float>() : 10000.0f;
        newWeather.vis = vMeters / 1852.0f; // Nautical miles (nm)
        newWeather.cloud_cover = current["cloud_cover"].is<int>() ? current["cloud_cover"].as<int>() : 50;
        newWeather.tamax = newWeather.ta; // Open-Meteo current API doesn't provide max/min easily without daily, so we just use current.
        newWeather.tamin = newWeather.ta;
        newWeather.ubi = "Open-Meteo";
        newWeather.valid = true;
        
        if (dataMutex != NULL) {
          xSemaphoreTake(dataMutex, portMAX_DELAY);
          currentWeather = newWeather;
          xSemaphoreGive(dataMutex);
        }
        
        Serial.println("Open-Meteo OK: " + String(newWeather.ta) + "C, code: " + String(newWeather.weather_code));
      }
    }
  } else {
    Serial.println("Open-Meteo error HTTP: " + String(code));
  }
  http.end();
}

void fetchISSLocation() {
  if (WiFi.status() != WL_CONNECTED) return;
  HTTPClient http;
  WiFiClientSecure client;
  client.setInsecure(); // wheretheiss.at uses HTTPS
  http.begin(client, "https://api.wheretheiss.at/v1/satellites/25544");
  http.setUserAgent("RadarFlightsESP32/1.0");
  http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
  http.setTimeout(5000);
  int code = http.GET();
  if (code == HTTP_CODE_OK) {
    String payload = http.getString();
    JsonDocument doc;
    if (!deserializeJson(doc, payload)) {
      if (doc.containsKey("latitude") && doc.containsKey("longitude")) {
        if (iss_lat != 0.0) {
          iss_last_lat = iss_lat;
          iss_last_lon = iss_lon;
        }
        iss_lat = doc["latitude"].as<float>();
        iss_lon = doc["longitude"].as<float>();
      }
    }
  }
  http.end();
}

void fetchISSPass() {
  if (pref_n2yo_key == "") {
    iss_next_pass_time     = 0;
    iss_next_pass_max_el   = 0;
    iss_next_pass_duration = 0;
    return;
  }
  if (WiFi.status() != WL_CONNECTED) return;

  // n2yo.com: próximos pasos visibles de la ISS (NORAD 25544) con elevación ≥10°
  // Endpoint: /rest/v1/satellite/visualpasses/25544/{lat}/{lon}/{alt}/{days}/{minElevation}&apiKey={key}
  String url = "https://api.n2yo.com/rest/v1/satellite/visualpasses/25544/"
               + String(pref_lat, 4) + "/"
               + String(pref_lon, 4) + "/0/2/10&apiKey=" + pref_n2yo_key;

  Serial.println("Consultando pases ISS n2yo...");

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.begin(client, url);
  http.setTimeout(10000);
  int code = http.GET();

  if (code == HTTP_CODE_OK) {
    String payload = http.getString();
    JsonDocument doc;
    if (!deserializeJson(doc, payload)) {
      JsonArray passes = doc["passes"];
      if (!passes.isNull() && passes.size() > 0) {
        // Obtener tiempo actual UTC en Unix
        struct tm now_tm;
        time_t now_unix = 0;
        if (getLocalTime(&now_tm, 10)) {
          // Convertir a UTC restando el offset
          struct tm utc_tm = now_tm;
          time_t local_unix = mktime(&utc_tm);
          now_unix = local_unix; // mktime() already returns the UTC epoch
        }

        // Buscar el primer paso que aún no haya empezado
        for (JsonVariant p : passes) {
          long startUTC = p["startUTC"].as<long>();
          int maxEl     = p["maxEl"].as<int>();
          int duration  = p["duration"].as<int>();
          if (startUTC > now_unix) {
            iss_next_pass_time     = startUTC;
            iss_next_pass_max_el   = maxEl;
            iss_next_pass_duration = duration;
            Serial.printf("Proximo paso ISS: UTC %ld, elev max %d°, %ds\n",
                          startUTC, maxEl, duration);
            break;
          }
        }
      } else {
        // Sin pasos visibles en los próximos 2 días
        iss_next_pass_time   = -1;
        iss_next_pass_max_el = 0;
        Serial.println("No hay pasos ISS visibles en 2 dias");
      }
    }
  } else {
    Serial.printf("Error n2yo: %d\n", code);
    addErrorLog("n2yo ISS: HTTP " + String(code));
  }
  http.end();
}

void fetchSunTimes() {
  if (WiFi.status() != WL_CONNECTED) return;
  String url = "https://api.sunrise-sunset.org/json?lat=" + String(pref_lat, 4) + "&lng=" + String(pref_lon, 4) + "&formatted=0";
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.begin(client, url);
  http.setTimeout(8000);
  int code = http.GET();
  if (code == HTTP_CODE_OK) {
    String payload = http.getString();
    JsonDocument doc;
    if (!deserializeJson(doc, payload)) {
      if (doc["status"] == "OK") {
        String sr = doc["results"]["sunrise"].as<String>();
        String ss = doc["results"]["sunset"].as<String>();
        String sn = doc["results"]["solar_noon"].as<String>();
        
        int y, M, d, h, m, s;
        if (sscanf(sr.c_str(), "%d-%d-%dT%d:%d:%d", &y, &M, &d, &h, &m, &s) == 6) {
          // Sun times come in UTC: convert with the real offset (DST aware, minutes included)
          int tz_mins = (int)(getCurrentUtcOffset() / 60);
          int tz_hours = tz_mins / 60;
          int tz_rem = tz_mins % 60;
          m += tz_rem;
          if (m >= 60) { m -= 60; h++; } else if (m < 0) { m += 60; h--; }
          h += tz_hours;
          if (h >= 24) h -= 24; else if (h < 0) h += 24;
          char buf[10];
          sprintf(buf, "%02d:%02d", h, m);
          sunriseTimeStr = String(buf);
          int sr_mins = h * 60 + m;
          
          if (sscanf(sn.c_str(), "%d-%d-%dT%d:%d:%d", &y, &M, &d, &h, &m, &s) == 6) {
            m += tz_rem; if (m >= 60) { m -= 60; h++; } else if (m < 0) { m += 60; h--; }
            h += tz_hours;
            if (h >= 24) h -= 24; else if (h < 0) h += 24;
            char buf[10];
            sprintf(buf, "%02d:%02d", h, m);
            solarNoonTimeStr = String(buf);
          }

          if (sscanf(ss.c_str(), "%d-%d-%dT%d:%d:%d", &y, &M, &d, &h, &m, &s) == 6) {
            m += tz_rem; if (m >= 60) { m -= 60; h++; } else if (m < 0) { m += 60; h--; }
            h += tz_hours;
            if (h >= 24) h -= 24; else if (h < 0) h += 24;
            sprintf(buf, "%02d:%02d", h, m);
            sunsetTimeStr = String(buf);
            int ss_mins = h * 60 + m;
            
            struct tm now_tm;
            if (getLocalTime(&now_tm)) {
               int now_mins = now_tm.tm_hour * 60 + now_tm.tm_min;
               if (now_mins >= sr_mins && now_mins <= ss_mins) {
                 // Day time (0.0 to 0.5)
                 sun_progress = ((float)(now_mins - sr_mins) / (float)(ss_mins - sr_mins)) * 0.5;
               } else {
                 // Night time (0.5 to 1.0)
                 int night_elapsed = (now_mins > ss_mins) ? (now_mins - ss_mins) : ((1440 - ss_mins) + now_mins);
                 int night_total = (1440 - ss_mins) + sr_mins;
                 sun_progress = 0.5 + ((float)night_elapsed / (float)night_total) * 0.5;
               }
            }
          }
        }
      }
    }
  }
  http.end();
}
bool fetchElectricityData() {
  if (WiFi.status() != WL_CONNECTED) return false;

  struct tm timeinfo;
  if (!getLocalTime(&timeinfo, 10)) return false;
  if (timeinfo.tm_year < 120) return false; // Esperar a que sincronice por NTP (2020+)

  // REData API: devuelve valores float directamente, sin necesidad de token
  char startDate[30], endDate[30];
  sprintf(startDate, "%04d-%02d-%02dT00:00", timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday);
  sprintf(endDate,   "%04d-%02d-%02dT23:59", timeinfo.tm_year + 1900, timeinfo.tm_mon + 1, timeinfo.tm_mday);

  String url = String("https://apidatos.ree.es/es/datos/mercados/precios-mercados-tiempo-real"
                      "?time_trunc=hour&geo_limit=peninsular&start_date=") + startDate + "&end_date=" + endDate;

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.begin(client, url);
  http.setTimeout(10000);
  http.addHeader("Accept", "application/json");
  http.addHeader("User-Agent", "Mozilla/5.0 (Windows NT 10.0; Win64; x64)");

  int httpCode = http.GET();
  if (httpCode > 0) {
    if (httpCode == HTTP_CODE_OK) {
      String payload = http.getString();
      
      JsonDocument doc;
      DeserializationError error = deserializeJson(doc, payload);

      if (!error) {
        // included[0] = PVPC, included[1] = Precio mercado spot
        JsonArray included = doc["included"];
        bool found = false;
        for (JsonObject entry : included) {
          if (String(entry["type"].as<const char*>()) == "PVPC") {
            JsonArray values = entry["attributes"]["values"];
            if (!values.isNull() && values.size() >= 24) {
              bool anyPrice = false;
              for (int h = 0; h < 24 && h < (int)values.size(); h++) {
                electricity_prices[h] = values[h]["value"].as<float>() / 1000.0f; // MWh → kWh
                if (electricity_prices[h] > 0.0001f) anyPrice = true;
              }
              if (anyPrice) {
                electricity_valid = true;
                lastElectricityFetch = millis();
                found = true;
                Serial.printf("Precios luz cargados: %.4f - %.4f €/kWh\n", electricity_prices[0], electricity_prices[23]);
                http.end();
                return true;
              } else {
                electricity_valid = false;
              }
            }
            break;
          }
        }
        if (!found) {
          electricity_valid = false;
          addErrorLog("Electricity: PVPC no encontrado en JSON");
        }
      } else {
        electricity_valid = false;
        Serial.print("Electricity JSON err: "); Serial.println(error.c_str());
        addErrorLog("Electricity JSON err: " + String(error.c_str()));
      }
    } else {
      electricity_valid = false;
      addErrorLog("Electricity HTTP " + String(httpCode));
      Serial.printf("Electricity HTTP error: %d\n", httpCode);
    }
  } else {
    electricity_valid = false;
    addErrorLog("Electricity API failed");
    Serial.println("Electricity conn error");
  }
  http.end();
  return false;
}
void fetchAirQuality() {
  if (WiFi.status() != WL_CONNECTED) return;

  // Nearest station by geo coordinates
  String url = "https://api.waqi.info/feed/geo:" + String(pref_lat, 4) + ";" + String(pref_lon, 4) + "/?token=" + pref_aqicn_token;
  Serial.println("Consultando calidad del aire: " + url);

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;
  http.begin(client, url);
  http.setTimeout(8000);
  int code = http.GET();

  if (code == HTTP_CODE_OK) {
    String payload = http.getString();
    JsonDocument doc;
    DeserializationError err = deserializeJson(doc, payload);
    if (!err && doc["status"] == "ok") {
      AirQualityData newAQI;
      newAQI.aqi = doc["data"]["aqi"].as<int>();

      // Sub-pollutants (may not always be present)
      JsonObject iaqi = doc["data"]["iaqi"];
      newAQI.pm25 = iaqi["pm25"]["v"] | -1.0f;
      newAQI.pm10 = iaqi["pm10"]["v"] | -1.0f;
      newAQI.o3   = iaqi["o3"]["v"]   | -1.0f;
      newAQI.no2  = iaqi["no2"]["v"]  | -1.0f;

      // Station name
      newAQI.stationName = doc["data"]["city"]["name"].as<String>();
      // Keep only last part after last comma for brevity
      int commaIdx = newAQI.stationName.lastIndexOf(',');
      if (commaIdx > 0) newAQI.stationName = newAQI.stationName.substring(0, commaIdx);
      if (newAQI.stationName.length() > 22) newAQI.stationName = newAQI.stationName.substring(0, 22);

      newAQI.valid = true;

      if (dataMutex != NULL) {
        xSemaphoreTake(dataMutex, portMAX_DELAY);
        currentAQI = newAQI;
        for (int i = 0; i < 23; i++) {
          aqiHistory[i] = aqiHistory[i+1];
        }
        aqiHistory[23] = newAQI.aqi;
        xSemaphoreGive(dataMutex);
      }
      Serial.printf("AQI: %d, PM2.5: %.1f, Estacion: %s\n", newAQI.aqi, newAQI.pm25, newAQI.stationName.c_str());
    } else {
      addErrorLog("AQI JSON err: " + String(doc["status"].as<String>()));
      Serial.println("AQI error: " + String(doc["status"].as<String>()));
    }
  } else {
    addErrorLog("AQI HTTP: " + String(code));
    Serial.println("AQI HTTP error: " + String(code));
  }
  http.end();
}

void fetchCryptoData() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (pref_crypto_coin == "") return;

  // Coinbase uses seconds for granularity: 900 (15m), 3600 (1h), 21600 (6h), 86400 (1d)
  String granularity = "900"; 
  if (pref_crypto_period == "1w") { granularity = "21600"; }
  else if (pref_crypto_period == "1m") { granularity = "86400"; }
  else if (pref_crypto_period == "1y") { granularity = "86400"; }

  auto fetchCoin = [&](String coin, float* targetArray, int* targetCount, String* targetPriceStr, String* targetChangeStr) {
    String url = "https://api.exchange.coinbase.com/products/" + coin + "-EUR/candles?granularity=" + granularity;
    Serial.println("Consultando Crypto Coinbase: " + url);

    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;
    http.begin(client, url);
    http.setTimeout(8000);
    http.addHeader("User-Agent", "RadarFlightsESP32");
    
    int code = http.GET();

    if (code == HTTP_CODE_OK) {
      String payload = http.getString();
      JsonDocument doc;
      DeserializationError err = deserializeJson(doc, payload);
      if (!err) {
        JsonArray arr = doc.as<JsonArray>();
        if (!arr.isNull() && arr.size() > 0) {
          if (dataMutex != NULL) xSemaphoreTake(dataMutex, portMAX_DELAY);
          *targetCount = 0;
          float firstPrice = 0;
          float lastPrice = 0;
          
          int limit = arr.size();
          if (pref_crypto_period == "1y") { limit = min((int)arr.size(), 300); }
          else if (pref_crypto_period == "1m") { limit = min((int)arr.size(), 30); }
          else if (pref_crypto_period == "1w") { limit = min((int)arr.size(), 28); }
          else { limit = min((int)arr.size(), 96); } 
          
          limit = min(limit, 100); 
          
          for (int i = limit - 1; i >= 0; i--) {
            JsonArray kline = arr[i].as<JsonArray>();
            if (!kline.isNull() && kline.size() >= 5) {
              float closePrice = kline[4].as<float>();
              if (*targetCount == 0) firstPrice = closePrice;
              targetArray[(*targetCount)++] = closePrice;
              lastPrice = closePrice;
            }
          }
          
          if (*targetCount > 0 && targetPriceStr != nullptr && targetChangeStr != nullptr) {
            float change = ((lastPrice - firstPrice) / firstPrice) * 100.0f;
            if (lastPrice >= 1000) *targetPriceStr = String(lastPrice, 0) + " EUR";
            else if (lastPrice >= 1) *targetPriceStr = String(lastPrice, 2) + " EUR";
            else *targetPriceStr = String(lastPrice, 4) + " EUR";
            
            *targetChangeStr = (change > 0 ? "+" : "") + String(change, 1) + "%";
          }
          if (dataMutex != NULL) xSemaphoreGive(dataMutex);
          http.end();
          return true;
        }
      } else {
        addErrorLog("Crypto JSON err");
      }
    } else {
      addErrorLog("Crypto HTTP: " + String(code));
    }
    http.end();
    return false;
  };

  bool success = fetchCoin(pref_crypto_coin, crypto_prices, &crypto_prices_count, &crypto_current_price, &crypto_change_pct);
  if (success) {
    if (pref_crypto_coin == "BTC") {
      if (dataMutex != NULL) xSemaphoreTake(dataMutex, portMAX_DELAY);
      crypto_btc_prices_count = crypto_prices_count;
      for (int i=0; i<crypto_prices_count; i++) crypto_btc_prices[i] = crypto_prices[i];
      lastCryptoFetch = millis();
      if (dataMutex != NULL) xSemaphoreGive(dataMutex);
    } else {
      if (fetchCoin("BTC", crypto_btc_prices, &crypto_btc_prices_count, nullptr, nullptr)) {
        lastCryptoFetch = millis();
      }
    }
  }
}

// ─── Fetch 3-day daily forecast from Open-Meteo ───────────────────────────────
void fetchForecast() {
  if (WiFi.status() != WL_CONNECTED) return;
  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient http;

  String url = "https://api.open-meteo.com/v1/forecast?latitude=" + String(pref_lat, 4)
             + "&longitude=" + String(pref_lon, 4)
             + "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_sum,precipitation_probability_max"
             + "&timezone=auto&forecast_days=3";
  http.begin(client, url);
  http.setTimeout(8000);
  int code = http.GET();
  if (code == 200) {
    String payload = http.getString();
    JsonDocument doc;
    if (!deserializeJson(doc, payload)) {
      JsonObject daily = doc["daily"];
      if (!daily.isNull()) {
        JsonArray codes  = daily["weather_code"];
        JsonArray tamaxA = daily["temperature_2m_max"];
        JsonArray taminA = daily["temperature_2m_min"];
        JsonArray precA  = daily["precipitation_sum"];
        JsonArray probA  = daily["precipitation_probability_max"];
        for (int i = 0; i < 3 && i < (int)codes.size(); i++) {
          forecast[i].weather_code = codes[i].as<int>();
          forecast[i].tamax        = tamaxA[i].as<float>();
          forecast[i].tamin        = taminA[i].as<float>();
          forecast[i].prec_sum     = precA[i].as<float>();
          if (!probA.isNull() && i < (int)probA.size()) {
            forecast[i].prec_prob  = probA[i].as<int>();
          } else {
            forecast[i].prec_prob  = (int)(forecast[i].prec_sum > 0.1f ? 80 : 20);
          }
          forecast[i].valid        = 1;
        }
        lastForecastFetch = millis();
        Serial.println("Forecast OK");
      }
    }
  } else {
    addErrorLog("Forecast HTTP " + String(code));
  }
  http.end();
}

// ─── Fetch latest RainViewer radar frame path ────────────────────────────────
void fetchRainViewerPath() {
  if (WiFi.status() != WL_CONNECTED) return;
  HTTPClient http;
  http.begin("https://api.rainviewer.com/public/weather-maps.json");
  http.setTimeout(6000);
  int code = http.GET();
  if (code == 200) {
    String payload = http.getString();
    JsonDocument doc;
    if (!deserializeJson(doc, payload)) {
      JsonArray frames = doc["radar"]["past"];
      if (!frames.isNull() && frames.size() > 0) {
        // Latest frame is the last element
        String path = frames[frames.size()-1]["path"].as<String>();
        rainviewer_tile_path = path;
        lastRainRadarFetch = millis();
        Serial.println("RainViewer path: " + path);
      }
    }
  } else {
    addErrorLog("RainViewer HTTP " + String(code));
  }
  http.end();
}
