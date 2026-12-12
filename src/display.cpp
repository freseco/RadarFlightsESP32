#include "display.h"
#include "world_map.h"

void animateZoom(bool zoomIn) {
  uint16_t radarColor = spr.color565(0, 180, 0);
  int frames = 25;
  int delayPerFrame = 15;
  
  for (int i = 0; i <= frames; i++) {
    float progress = (float)i / frames; // 0.0 to 1.0
    spr.fillSprite(TFT_BLACK);
    
    float r0, r1, r2, r3;
    if (zoomIn) {
      r0 = (radarRadius * 0.33) * progress; 
      r1 = radarRadius * 0.33 + (radarRadius * 0.33) * progress;
      r2 = radarRadius * 0.66 + (radarRadius * 0.34) * progress;
      r3 = radarRadius + (radarRadius * 0.33) * progress;
    } else {
      r0 = radarRadius * 0.33 * (1.0 - progress);
      r1 = radarRadius * 0.66 - (radarRadius * 0.33) * progress;
      r2 = radarRadius - (radarRadius * 0.34) * progress;
      r3 = (radarRadius * 1.33) - (radarRadius * 0.33) * progress;
    }
    
    if (r0 > 0 && r0 <= 120) spr.drawCircle(centerX, centerY, r0, radarColor);
    if (r1 > 0 && r1 <= 120) spr.drawCircle(centerX, centerY, r1, radarColor);
    if (r2 > 0 && r2 <= 120) spr.drawCircle(centerX, centerY, r2, radarColor);
    if (r3 > 0 && r3 <= 120) spr.drawCircle(centerX, centerY, r3, radarColor);
    
    spr.drawLine(centerX, centerY - radarRadius, centerX, centerY + radarRadius, radarColor);
    spr.drawLine(centerX - radarRadius, centerY, centerX + radarRadius, centerY, radarColor);
    
    spr.setTextColor(TFT_WHITE, TFT_BLACK);
    spr.setTextDatum(MC_DATUM);
    spr.drawString(tr("N", "N"), centerX, 8);
    spr.drawString(tr("S", "S"), centerX, 240 - 8); 
    spr.drawString(tr("E", "E"), 240 - 8, centerY);
    spr.drawString(tr("O", "W"), 8, centerY);
    
    spr.pushSprite(0, 0);
    delay(delayPerFrame);
  }
}

void drawSplashScreen(String wifiStatus, uint16_t wifiColor) {
  tft.fillScreen(TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  
  tft.setTextColor(tft.color565(0, 220, 0), TFT_BLACK); 
  tft.drawString("RadarFlights", centerX, 40);
  
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.drawString(tr("Por Freseco (2026)", "By Freseco (2026)"), centerX, 70);
  
  tft.setTextColor(tft.color565(180, 180, 180), TFT_BLACK);
  tft.drawString("freseco@gmail.com", centerX, 100);
  
  tft.setTextColor(tft.color565(100, 150, 255), TFT_BLACK);
  tft.drawString(tr("Datos: OpenSky Network", "Data: OpenSky Network"), centerX, 130);

  tft.setTextColor(tft.color565(200, 200, 200), TFT_BLACK);
  tft.drawString("v" + FIRMWARE_VERSION, centerX, 160);
  
  tft.setTextColor(wifiColor, TFT_BLACK);
  tft.drawString(wifiStatus, centerX, 190);
}

void drawRadarUI() {
  spr.fillSprite(TFT_BLACK);
  spr.setTextSize(1);
  spr.setTextFont(1);
  
  uint16_t radarColor = spr.color565(0, 180, 0);
  spr.drawCircle(centerX, centerY, radarRadius, radarColor);
  spr.drawCircle(centerX, centerY, radarRadius * 0.66, radarColor);
  spr.drawCircle(centerX, centerY, radarRadius * 0.33, radarColor);
  
  spr.drawLine(centerX, centerY - radarRadius, centerX, centerY + radarRadius, radarColor);
  spr.drawLine(centerX - radarRadius, centerY, centerX + radarRadius, centerY, radarColor);
  
  spr.setTextColor(TFT_WHITE, TFT_BLACK);
  spr.setTextDatum(MC_DATUM);
  spr.drawString(tr("N", "N"), centerX, 8);
  spr.drawString(tr("S", "S"), centerX, 240 - 8); 
  spr.drawString(tr("E", "E"), 240 - 8, centerY);
  spr.drawString(tr("O", "W"), 8, centerY);
  
  if (pref_airport_id != "" && !pref_geoip) {
    spr.setTextColor(spr.color565(100, 100, 100), TFT_BLACK);
    spr.drawString(pref_airport_id, centerX, centerY + 12);
  }
  
  spr.setTextDatum(MR_DATUM);
  spr.drawString(String((int)pref_rad) + "km", centerX + radarRadius - 20, centerY + 12);
  
  spr.setTextDatum(BC_DATUM);
  
  std::vector<Airplane> localPlanes;
  if (dataMutex != NULL) {
    xSemaphoreTake(dataMutex, portMAX_DELAY);
    localPlanes = planes;
    xSemaphoreGive(dataMutex);
  } else {
    localPlanes = planes;
  }

  //    <a href="https://opensky-network.org/aircraft-profile" target="_blank" style="color: #4CAF50; text-decoration: none; font-size: 16px;">🌍 Ver en OpenSky Network</a>
  int count = 0;
  for (int i = 0; i < localPlanes.size(); i++) {
    if (localPlanes[i].distanceKm <= pref_rad) count++;
  }
  if (count > pref_max_planes) count = pref_max_planes;
  
  String planesText = tr("Aviones: ", "Planes: ") + String(count);
  spr.drawString(planesText, centerX, 240 - 20);
  
  // Mostrar solo el último octeto de la IP, asegurando que quede dentro de pantallas circulares
  IPAddress ip = WiFi.localIP();
  String ipEnd = "." + String(ip[3]);
  spr.setTextDatum(ML_DATUM);
  spr.setTextColor(spr.color565(80, 80, 80), TFT_BLACK); // Un poco más visible
  spr.drawString(ipEnd, centerX + 4, 45);
  
  if (apiErrorMsg != "") {
    spr.setTextDatum(MC_DATUM);
    spr.setTextColor(TFT_RED, TFT_BLACK);
    spr.drawString(apiErrorMsg, centerX, centerY - 20); // En medio de la pantalla
  }
}

void drawPlanes() {
  uint16_t planeColor = TFT_RED;
  if (pref_color == "blue") planeColor = TFT_BLUE;
  else if (pref_color == "orange") planeColor = TFT_ORANGE;
  
  uint16_t textColor = spr.color565(200, 200, 0); 
  
  spr.setTextDatum(ML_DATUM);
  
  int drawn = 0;
  
  std::vector<Airplane> localPlanes;
  if (dataMutex != NULL) {
    xSemaphoreTake(dataMutex, portMAX_DELAY);
    localPlanes = planes;
    xSemaphoreGive(dataMutex);
  } else {
    localPlanes = planes;
  }
  
  for (int i = 0; i < localPlanes.size(); i++) {
    if (drawn >= pref_max_planes) break; // Limitar aviones dibujados
    
    Airplane p = localPlanes[i];
    
    if (p.landedTime != 0) {
      // Blink at 4Hz (every 125ms on, 125ms off)
      if ((millis() / 125) % 2 == 0) {
        drawn++;
        continue;
      }
    }
    
    if (p.distanceKm > pref_rad + 5.0) continue;
    
    float rad = (p.bearingDeg - 90.0) * M_PI / 180.0;
    
    if (p.distanceKm > pref_rad) {
      int px = centerX + ((radarRadius + 4) * cos(rad));
      int py = centerY + ((radarRadius + 4) * sin(rad));
      spr.fillCircle(px, py, 2, TFT_RED);
      drawn++;
      continue;
    }
    
    float screenDist = (p.distanceKm / pref_rad) * radarRadius;
    
    int px = centerX + (screenDist * cos(rad));
    int py = centerY + (screenDist * sin(rad));
    
    float headRad = (p.heading - 90.0) * M_PI / 180.0;
    float c_rad = cos(headRad);
    float s_rad = sin(headRad);
    
    auto rotate = [&](float x, float y, int& outX, int& outY) {
      outX = px + (int)roundf(x * c_rad - y * s_rad);
      outY = py + (int)roundf(x * s_rad + y * c_rad);
    };

    auto drawAirliner = [&](float s) {
      int nX, nY, tX, tY, fLX, fLY, fRX, fRY;
      rotate(8.0f * s, 0.0f, nX, nY);
      rotate(-8.0f * s, 0.0f, tX, tY);
      rotate(1.0f * s, -1.2f * s, fLX, fLY);
      rotate(1.0f * s,  1.2f * s, fRX, fRY);

      int wLeadX, wLeadY, wTrailX, wTrailY, wLX, wLY, wRX, wRY;
      rotate(3.0f * s, 0.0f, wLeadX, wLeadY);
      rotate(-1.2f * s, 0.0f, wTrailX, wTrailY);
      rotate(-3.0f * s, -7.8f * s, wLX, wLY);
      rotate(-3.0f * s,  7.8f * s, wRX, wRY);

      int stLeadX, stLeadY, stTrailX, stTrailY, stLX, stLY, stRX, stRY;
      rotate(-4.8f * s, 0.0f, stLeadX, stLeadY);
      rotate(-7.2f * s, 0.0f, stTrailX, stTrailY);
      rotate(-8.0f * s, -3.6f * s, stLX, stLY);
      rotate(-8.0f * s,  3.6f * s, stRX, stRY);

      // Fuselaje
      spr.fillTriangle(nX, nY, fLX, fLY, fRX, fRY, planeColor);
      spr.fillTriangle(tX, tY, fLX, fLY, fRX, fRY, planeColor);
      spr.drawLine(nX, nY, tX, tY, planeColor);
      // Alas principales en flecha
      spr.fillTriangle(wLeadX, wLeadY, wTrailX, wTrailY, wLX, wLY, planeColor);
      spr.fillTriangle(wLeadX, wLeadY, wTrailX, wTrailY, wRX, wRY, planeColor);
      // Estabilizadores de cola
      spr.fillTriangle(stLeadX, stLeadY, stTrailX, stTrailY, stLX, stLY, planeColor);
      spr.fillTriangle(stLeadX, stLeadY, stTrailX, stTrailY, stRX, stRY, planeColor);
    };

    if (p.category == 8) { // Helicóptero
      int tX, tY;
      rotate(-7, 0, tX, tY); 
      spr.fillCircle(px, py, 3, planeColor);
      spr.drawLine(px, py, tX, tY, planeColor);
      spr.drawPixel(tX, tY, TFT_WHITE);
    } else if (p.category == 9 || p.category == 12) { // Planeador o Ultraligero
      int wlX, wlY, wrX, wrY, bX, bY;
      rotate(2, -8, wlX, wlY);
      rotate(2, 8, wrX, wrY);
      rotate(-2, 0, bX, bY);
      spr.drawLine(px, py, wlX, wlY, planeColor);
      spr.drawLine(px, py, wrX, wrY, planeColor);
      spr.drawLine(px, py, bX, bY, planeColor);
    } else if (p.category == 11) { // Dron
      int p1X, p1Y, p2X, p2Y, p3X, p3Y, p4X, p4Y;
      rotate(3, 3, p1X, p1Y);
      rotate(3, -3, p2X, p2Y);
      rotate(-3, 3, p3X, p3Y);
      rotate(-3, -3, p4X, p4Y);
      spr.fillRect(p1X-1, p1Y-1, 2, 2, planeColor);
      spr.fillRect(p2X-1, p2Y-1, 2, 2, planeColor);
      spr.fillRect(p3X-1, p3Y-1, 2, 2, planeColor);
      spr.fillRect(p4X-1, p4Y-1, 2, 2, planeColor);
      spr.drawPixel(px, py, TFT_WHITE);
    } else if (p.category == 10) { // Globo
      spr.fillCircle(px, py, 4, planeColor);
      int sqX, sqY;
      rotate(-5, 0, sqX, sqY);
      spr.fillRect(sqX - 1, sqY - 1, 3, 3, TFT_WHITE);
    } else if (p.category == 16 || p.category == 17) { // Vehículos de superficie
      spr.fillRect(px - 2, py - 2, 5, 5, planeColor);
    } else if (p.category == 1) { // Avioneta / Avión Pequeño
      int nX, nY, wlX, wlY, wrX, wrY, tailX, tailY, tlX, tlY, trX, trY;
      rotate(5, 0, nX, nY);
      rotate(1, -5, wlX, wlY);
      rotate(1, 5, wrX, wrY);
      rotate(-5, 0, tailX, tailY);
      rotate(-4, -2.5f, tlX, tlY);
      rotate(-4,  2.5f, trX, trY);
      spr.drawLine(nX, nY, tailX, tailY, planeColor);
      spr.drawLine(wlX, wlY, wrX, wrY, planeColor);
      spr.drawLine(tlX, tlY, trX, trY, planeColor);
    } else if (p.category == 5) { // Avión Pesado (Jumbo)
      drawAirliner(1.25f);
    } else { // Avión Comercial Estándar
      drawAirliner(1.0f);
    }
    
    String cs = p.callsign;
    cs.trim(); 
    
    spr.setTextDatum(ML_DATUM);
    int textX = px + 10;
    
    bool hasCs = (cs.length() > 0);
    bool hasAlt = (p.altitude > 0);
    
    String altStr = "";
    if (pref_units == "ft") {
      altStr = String((int)(p.altitude * 3.28084)) + "ft";
    } else {
      altStr = String((int)p.altitude) + "m";
    }

    if (hasCs && hasAlt) {
      spr.setTextColor(textColor);
      spr.drawString(cs, textX, py - 5);
      spr.setTextColor(TFT_WHITE);
      spr.drawString(altStr, textX, py + 5);
    } else if (hasCs) {
      spr.setTextColor(textColor);
      spr.drawString(cs, textX, py);
    } else if (hasAlt) {
      spr.setTextColor(TFT_WHITE);
      spr.drawString(altStr, textX, py);
    }
    
    drawn++;
  }
}

void drawTimeUI(struct tm* timeinfo) {
  spr.fillSprite(TFT_BLACK);
  
  char timeStr[10];
  sprintf(timeStr, "%02d:%02d", timeinfo->tm_hour, timeinfo->tm_min);
  
  char dateStr[15];
  sprintf(dateStr, "%02d/%02d/%04d", timeinfo->tm_mday, timeinfo->tm_mon + 1, timeinfo->tm_year + 1900);
  
  spr.setTextDatum(MC_DATUM);
  
  spr.setTextFont(2);
  spr.setTextSize(1);
  spr.setTextColor(spr.color565(255, 150, 150), TFT_BLACK);
  String cpuStr = "CPU: " + String((int)temperatureRead());
  spr.drawString(cpuStr, centerX, centerY - 90);
  int cpuW = spr.textWidth(cpuStr);
  spr.drawCircle(centerX + cpuW / 2 + 5, centerY - 90 - 6, 2, spr.color565(255, 150, 150));
  
  spr.setTextFont(4);
  spr.setTextSize(2); 
  spr.setTextColor(TFT_WHITE, TFT_BLACK);
  spr.drawString(timeStr, centerX, centerY - 30);
  
  spr.setTextFont(2);
  spr.setTextSize(2);
  spr.setTextColor(spr.color565(200, 200, 200), TFT_BLACK);
  spr.drawString(dateStr, centerX, centerY + 15);
  
  spr.setTextColor(spr.color565(150, 200, 255), TFT_BLACK);
  spr.drawString(pref_country, centerX, centerY + 45);
  
  int dbm = WiFi.RSSI();
  int wifiQuality = (dbm <= -100) ? 0 : ((dbm >= -50) ? 100 : 2 * (dbm + 100));
  spr.setTextColor(spr.color565(100, 255, 100), TFT_BLACK);
  spr.drawString("WiFi: " + String(wifiQuality) + "%", centerX, centerY + 75);
  
  spr.setTextFont(1); // Restore default font
  spr.setTextSize(1); // Restore size
  spr.pushSprite(0, 0);
}

void drawAnalogTimeUI(struct tm* timeinfo) {
  spr.fillSprite(TFT_BLACK);
  
  // Dibujar esfera del reloj
  uint16_t faceColor = spr.color565(30, 30, 30);
  spr.fillCircle(centerX, centerY, 118, faceColor);
  spr.drawCircle(centerX, centerY, 118, spr.color565(100, 100, 100));
  spr.drawCircle(centerX, centerY, 119, spr.color565(100, 100, 100));
  
  // Dibujar marcas de las horas y números principales
  spr.setTextDatum(MC_DATUM);
  spr.setTextFont(4);
  spr.setTextSize(1);
  spr.setTextColor(TFT_WHITE, faceColor);
  
  for (int i = 0; i < 12; i++) {
    float angle = i * 30.0 * M_PI / 180.0;
    int x1 = centerX + 108 * sin(angle);
    int y1 = centerY - 108 * cos(angle);
    int x2 = centerX + 118 * sin(angle);
    int y2 = centerY - 118 * cos(angle);
    
    if (i == 0) {
      spr.drawString("12", centerX, centerY - 98);
    } else if (i == 3) {
      spr.drawString("3", centerX + 98, centerY);
    } else if (i == 6) {
      spr.drawString("6", centerX, centerY + 98);
    } else if (i == 9) {
      spr.drawString("9", centerX - 98, centerY);
    } else {
      spr.drawLine(centerX + 110 * sin(angle), centerY - 110 * cos(angle), x2, y2, spr.color565(180, 180, 180));
    }
  }
  
  // Mostrar AM o PM
  spr.setTextDatum(MC_DATUM);
  spr.setTextFont(2);
  spr.setTextSize(1);
  spr.setTextColor(spr.color565(200, 200, 200), faceColor);
  String ampm = (timeinfo->tm_hour < 12) ? "AM" : "PM";
  spr.drawString(ampm, centerX + 22, centerY - 96);

  // Apertura clásica de fase lunar (estilo reloj mecánico)
  float moon_fraction = getMoonPhaseFraction(timeinfo->tm_year + 1900, timeinfo->tm_mon + 1, timeinfo->tm_mday);
  int mX = centerX;
  int mY = centerY - 35; // Bajado un poco para no tapar el 12
  int R = 48; // Radio de la apertura principal (doble)

  // 1. Fondo azul noche (bóveda celeste)
  uint16_t skyColor = spr.color565(10, 20, 60);
  spr.fillCircle(mX, mY, R, skyColor);
  
  // 2. Estrellas estáticas en el fondo (escaladas)
  spr.drawPixel(mX - 20, mY - 30, TFT_WHITE);
  spr.drawPixel(mX + 24, mY - 20, TFT_WHITE);
  spr.drawPixel(mX + 10, mY - 40, TFT_WHITE);
  spr.drawPixel(mX - 36, mY - 10, TFT_WHITE);
  spr.drawPixel(mX + 30, mY - 35, TFT_WHITE);
  spr.drawPixel(mX - 5,  mY - 15, TFT_WHITE);

  // 3. Dibujar la luna (se mueve en arco según la fracción)
  // moon_fraction va de 0.0 (nueva) a 0.5 (llena) a 1.0 (nueva)
  float moonAngle = (-180.0 + moon_fraction * 180.0) * M_PI / 180.0;
  int mR = 24; // Radio de la luna (doble)
  int orbitR = 24; // Radio de la órbita (R - mR)
  int moonX = mX + orbitR * cos(moonAngle);
  int moonY = mY + orbitR * sin(moonAngle);
  uint16_t moonColor = spr.color565(255, 240, 150);
  spr.fillCircle(moonX, moonY, mR, moonColor);

  // 4. Máscara inferior para crear la apertura con forma de "pecho"
  spr.fillRect(mX - R, mY, R * 2 + 1, R + 1, faceColor);
  
  // Dos círculos que suben para hacer la forma característica (mismo radio que la luna)
  int humpR = 24; 
  spr.fillCircle(mX - humpR, mY, humpR, faceColor);
  spr.fillCircle(mX + humpR, mY, humpR, faceColor);
  
  // Contorno sutil del arco superior y los humps
  spr.drawCircle(mX, mY, R, spr.color565(80, 80, 80));
  spr.drawCircle(mX - humpR, mY, humpR, spr.color565(80, 80, 80));
  spr.drawCircle(mX + humpR, mY, humpR, spr.color565(80, 80, 80));
  // Limpiar contorno inferior que se haya salido de los humps
  spr.fillRect(mX - R, mY + 1, R * 2 + 1, R, faceColor);
  
  // Calcular ángulos de las agujas
  float secAngle = timeinfo->tm_sec * 6.0 * M_PI / 180.0;
  float minAngle = (timeinfo->tm_min + timeinfo->tm_sec / 60.0) * 6.0 * M_PI / 180.0;
  float hrAngle = (timeinfo->tm_hour % 12 + timeinfo->tm_min / 60.0) * 30.0 * M_PI / 180.0;
  
  // Aguja de las horas (más gruesa, dibujando triángulos o varias líneas)
  int hx = centerX + 65 * sin(hrAngle);
  int hy = centerY - 65 * cos(hrAngle);
  spr.drawLine(centerX, centerY, hx, hy, TFT_WHITE);
  spr.drawLine(centerX + 1, centerY, hx + 1, hy, TFT_WHITE);
  spr.drawLine(centerX, centerY + 1, hx, hy + 1, TFT_WHITE);
  
  // Aguja de los minutos
  int mx = centerX + 100 * sin(minAngle);
  int my = centerY - 100 * cos(minAngle);
  spr.drawLine(centerX, centerY, mx, my, spr.color565(200, 200, 200));
  spr.drawLine(centerX + 1, centerY + 1, mx, my, spr.color565(200, 200, 200));
  
  // Aguja de los segundos (roja y delgada)
  spr.drawLine(centerX, centerY, centerX + 115 * sin(secAngle), centerY - 115 * cos(secAngle), TFT_RED);
  
  // Centro del reloj
  spr.fillCircle(centerX, centerY, 4, TFT_RED);
  
  // Mostrar la fecha abajo del reloj en digital
  char dateStr[15];
  sprintf(dateStr, "%02d/%02d", timeinfo->tm_mday, timeinfo->tm_mon + 1);
  spr.setTextDatum(MC_DATUM);
  spr.setTextFont(2);
  spr.setTextSize(1);
  spr.setTextColor(spr.color565(150, 200, 255), faceColor);
  spr.drawString(dateStr, centerX, centerY + 70);

  int dbm = WiFi.RSSI();
  int wifiQuality = (dbm <= -100) ? 0 : ((dbm >= -50) ? 100 : 2 * (dbm + 100));
  spr.setTextColor(spr.color565(100, 255, 100), faceColor);
  spr.drawString("WiFi", centerX + 55, centerY - 8);
  spr.drawString(String(wifiQuality) + "%", centerX + 55, centerY + 8);

  // CPU temperature on the left side of the clock face
  spr.setTextColor(spr.color565(255, 150, 150), faceColor);
  spr.drawString("CPU", centerX - 45, centerY - 8);
  String cpuStrA = String((int)temperatureRead());
  spr.drawString(cpuStrA, centerX - 45, centerY + 8);
  int cpuWA = spr.textWidth(cpuStrA);
  spr.drawCircle(centerX - 45 + cpuWA / 2 + 5, centerY + 8 - 6, 2, spr.color565(255, 150, 150));

  spr.pushSprite(0, 0);
}

struct BlinkStar24h {
  int x, y;
  uint8_t maxBrightness;
  float phase;
  float speed;
};

struct ShootingStar24h {
  float x, y;
  float vx, vy;
  int len;
  bool active;
  unsigned long startMs;
  unsigned long durationMs;
};

struct Bird24h {
  float x, y;
  float vx, vy;
  bool active;
  unsigned long startMs;
  unsigned long durationMs;
  float flapSpeed;
};

static BlinkStar24h mStars24[40];
static ShootingStar24h mShoot24[2];
static Bird24h mBirds[4];
static bool anim24hInit = false;

void drawAnalog24hTimeUI(struct tm* timeinfo) {
  if (!anim24hInit) {
    for (int i = 0; i < 40; i++) {
      mStars24[i].x = random(0, 240);
      mStars24[i].y = random(0, 240);
      mStars24[i].maxBrightness = random(100, 255);
      mStars24[i].phase = random(0, 314) / 100.0;
      mStars24[i].speed = random(2, 10) / 100.0;
    }
    for (int i = 0; i < 2; i++) mShoot24[i].active = false;
    for (int i = 0; i < 4; i++) mBirds[i].active = false;
    anim24hInit = true;
  }
  
  spr.fillSprite(TFT_BLACK);
  unsigned long now = millis();
  
  // Dibujar estrellas parpadeantes (noche)
  for (int i = 0; i < 40; i++) {
    int dx = mStars24[i].x - centerX;
    int dy = mStars24[i].y - centerY;
    float r = sqrt(dx*dx + dy*dy);
    if (r > 91) {
      float angle = atan2(dx, -dy) * 180.0 / M_PI;
      if (angle < 0) angle += 360;
      float h_star = angle / 15.0;
      if (h_star < 7 || h_star > 20) {
        mStars24[i].phase += mStars24[i].speed;
        int b = mStars24[i].maxBrightness * abs(sin(mStars24[i].phase));
        spr.drawPixel(mStars24[i].x, mStars24[i].y, spr.color565(b, b, b));
      }
    }
  }

  // Estrellas fugaces (noche)
  for (int i = 0; i < 2; i++) {
    if (!mShoot24[i].active) {
      if (random(1000) < 5) {
        mShoot24[i].active = true;
        mShoot24[i].startMs = now;
        mShoot24[i].durationMs = random(400, 1000);
        mShoot24[i].len = random(5, 15);
        if (random(2) == 0) {
          mShoot24[i].x = random(0, 100);
          mShoot24[i].y = random(0, 60);
          mShoot24[i].vx = random(30, 80) / 10.0;
          mShoot24[i].vy = random(10, 40) / 10.0;
        } else {
          mShoot24[i].x = random(140, 240);
          mShoot24[i].y = random(0, 60);
          mShoot24[i].vx = -random(30, 80) / 10.0;
          mShoot24[i].vy = random(10, 40) / 10.0;
        }
      }
    } else {
      float t = (float)(now - mShoot24[i].startMs) / mShoot24[i].durationMs;
      if (t > 1.0) {
        mShoot24[i].active = false;
      } else {
        mShoot24[i].x += mShoot24[i].vx;
        mShoot24[i].y += mShoot24[i].vy;
        int dx = (int)mShoot24[i].x - centerX;
        int dy = (int)mShoot24[i].y - centerY;
        float r = sqrt(dx*dx + dy*dy);
        if (r > 91) {
          float angle = atan2(dx, -dy) * 180.0 / M_PI;
          if (angle < 0) angle += 360;
          float h_star = angle / 15.0;
          if (h_star < 7 || h_star > 20) {
            float tailX = mShoot24[i].x - (mShoot24[i].vx * mShoot24[i].len * 0.1);
            float tailY = mShoot24[i].y - (mShoot24[i].vy * mShoot24[i].len * 0.1);
            spr.drawLine((int)mShoot24[i].x, (int)mShoot24[i].y, (int)tailX, (int)tailY, TFT_WHITE);
          }
        }
      }
    }
  }

  // Pájaros (día)
  for (int i = 0; i < 4; i++) {
    if (!mBirds[i].active) {
      if (random(1000) < 10) {
        mBirds[i].active = true;
        mBirds[i].startMs = now;
        mBirds[i].durationMs = random(4000, 8000);
        mBirds[i].flapSpeed = random(20, 50) / 100.0;
        if (random(2) == 0) {
          mBirds[i].x = 0;
          mBirds[i].y = random(150, 240);
          mBirds[i].vx = random(10, 30) / 10.0;
          mBirds[i].vy = random(-10, 10) / 10.0;
        } else {
          mBirds[i].x = 240;
          mBirds[i].y = random(150, 240);
          mBirds[i].vx = -random(10, 30) / 10.0;
          mBirds[i].vy = random(-10, 10) / 10.0;
        }
      }
    } else {
      float t = (float)(now - mBirds[i].startMs) / mBirds[i].durationMs;
      if (t > 1.0 || mBirds[i].x < -10 || mBirds[i].x > 250 || mBirds[i].y < -10 || mBirds[i].y > 250) {
        mBirds[i].active = false;
      } else {
        mBirds[i].x += mBirds[i].vx;
        mBirds[i].y += mBirds[i].vy;
        int dx = (int)mBirds[i].x - centerX;
        int dy = (int)mBirds[i].y - centerY;
        float r = sqrt(dx*dx + dy*dy);
        if (r > 91) {
          float angle = atan2(dx, -dy) * 180.0 / M_PI;
          if (angle < 0) angle += 360;
          float h_bird = angle / 15.0;
          if (h_bird >= 7 && h_bird <= 20) {
            float flapOffset = sin((now - mBirds[i].startMs) * mBirds[i].flapSpeed) * 3.0;
            spr.drawLine((int)mBirds[i].x, (int)mBirds[i].y, (int)mBirds[i].x - 4, (int)mBirds[i].y - 2 + (int)flapOffset, spr.color565(150, 150, 150));
            spr.drawLine((int)mBirds[i].x, (int)mBirds[i].y, (int)mBirds[i].x + 4, (int)mBirds[i].y - 2 + (int)flapOffset, spr.color565(150, 150, 150));
          }
        }
      }
    }
  }

  uint16_t faceColor = spr.color565(30, 30, 30);
  spr.fillCircle(centerX, centerY, 90, faceColor);
  
  // Dibujar el borde, pintándolo amarillo en las horas de luz de sol (ej. 7 a 20)
  spr.drawCircle(centerX, centerY, 90, spr.color565(100, 100, 100));
  spr.drawCircle(centerX, centerY, 91, spr.color565(100, 100, 100));
  
  for (int i = 0; i < 360; i++) {
    float h = i / 15.0;
    if (h >= 7 && h <= 20) {
      float angle = i * M_PI / 180.0;
      int x = centerX + 90 * sin(angle);
      int y = centerY - 90 * cos(angle);
      int x2 = centerX + 91 * sin(angle);
      int y2 = centerY - 91 * cos(angle);
      spr.drawPixel(x, y, TFT_YELLOW);
      spr.drawPixel(x2, y2, TFT_YELLOW);
    }
  }

  // Dibujar marcas de las horas y números principales (cada 3 horas)
  spr.setTextDatum(MC_DATUM);
  spr.setTextFont(2);
  spr.setTextSize(1);
  spr.setTextColor(TFT_WHITE, faceColor);
  
  for (int i = 0; i < 24; i++) {
    float angle = i * 15.0 * M_PI / 180.0;
    int x1 = centerX + 80 * sin(angle);
    int y1 = centerY - 80 * cos(angle);
    int x2 = centerX + 90 * sin(angle);
    int y2 = centerY - 90 * cos(angle);
    
    if (i % 3 == 0) {
      int tx = centerX + 75 * sin(angle);
      int ty = centerY - 75 * cos(angle);
      spr.drawString(i == 0 ? "24h" : String(i), tx, ty);
    } else {
      spr.drawLine(centerX + 85 * sin(angle), centerY - 85 * cos(angle), x2, y2, spr.color565(180, 180, 180));
    }
  }

  // Pequeña fase lunar
  int phase = getMoonPhase(timeinfo->tm_year + 1900, timeinfo->tm_mon + 1, timeinfo->tm_mday);
  int mX = centerX;
  int mY = centerY - 45;
  int mR = 12;
  uint16_t moonColor = spr.color565(240, 240, 200); 
  
  spr.fillCircle(mX, mY, mR, moonColor);
  
  switch(phase) {
    case 0: spr.fillCircle(mX, mY, mR, faceColor); break;
    case 1: spr.fillCircle(mX - 5, mY, mR, faceColor); break;
    case 2: spr.fillRect(mX - mR, mY - mR, mR, mR * 2, faceColor); break;
    case 3: spr.fillCircle(mX - 10, mY, mR, faceColor); break;
    case 4: break;
    case 5: spr.fillCircle(mX + 10, mY, mR, faceColor); break;
    case 6: spr.fillRect(mX, mY - mR, mR, mR * 2, faceColor); break;
    case 7: spr.fillCircle(mX + 5, mY, mR, faceColor); break;
  }
  
  spr.drawCircle(mX, mY, mR, spr.color565(100, 100, 100));

  spr.setTextDatum(MC_DATUM);
  spr.setTextFont(2);
  spr.setTextSize(1);
  spr.setTextColor(spr.color565(200, 200, 200), faceColor);
  
  char dateStr[10];
  sprintf(dateStr, "%02d/%02d", timeinfo->tm_mday, timeinfo->tm_mon + 1);
  spr.drawString(dateStr, centerX, centerY + 55); 

  String ampm = (timeinfo->tm_hour < 12) ? "AM" : "PM";
  spr.drawString(ampm, centerX, centerY + 35);

  int dbm = WiFi.RSSI();
  int wifiQuality = (dbm <= -100) ? 0 : ((dbm >= -50) ? 100 : 2 * (dbm + 100));
  spr.setTextColor(spr.color565(100, 255, 100), faceColor);
  spr.drawString("WiFi", centerX + 45, centerY - 8);
  spr.drawString(String(wifiQuality) + "%", centerX + 45, centerY + 8);

  // Icono del clima en el centro de las horas de luz (aprox 13:30)
  float sunAngle = 13.5 * 15.0 * M_PI / 180.0;
  int sunX = centerX + 105 * sin(sunAngle);
  int sunY = centerY - 105 * cos(sunAngle);
  
  WeatherData cw24;
  if (dataMutex != NULL) {
    xSemaphoreTake(dataMutex, portMAX_DELAY);
    cw24 = currentWeather;
    xSemaphoreGive(dataMutex);
  } else {
    cw24 = currentWeather;
  }
  
  if (!cw24.valid || (cw24.prec == 0.0 && cw24.hr <= 85.0)) {
    spr.fillCircle(sunX, sunY, 8, TFT_YELLOW);
    for(int i=0; i<8; i++) {
       float a = i * 45 * M_PI / 180.0;
       spr.drawLine(sunX + cos(a)*10, sunY + sin(a)*10, sunX + cos(a)*14, sunY + sin(a)*14, TFT_YELLOW);
    }
  } else if (cw24.prec > 0.0) {
    uint16_t cColor = spr.color565(100, 100, 100);
    spr.fillCircle(sunX, sunY-3, 6, cColor);
    spr.fillCircle(sunX - 6, sunY, 5, cColor);
    spr.fillCircle(sunX + 6, sunY, 5, cColor);
    spr.fillRect(sunX - 6, sunY, 12, 5, cColor);
    int rainOffset = (millis() % 1000) / 200;
    uint16_t rColor = spr.color565(0, 150, 255);
    spr.drawLine(sunX - 4, sunY + 6 + rainOffset, sunX - 5, sunY + 8 + rainOffset, rColor);
    spr.drawLine(sunX, sunY + 8 + rainOffset, sunX - 1, sunY + 10 + rainOffset, rColor);
    spr.drawLine(sunX + 4, sunY + 6 + rainOffset, sunX + 3, sunY + 8 + rainOffset, rColor);
  } else {
    uint16_t cColor = spr.color565(180, 180, 180);
    spr.fillCircle(sunX, sunY-3, 6, cColor);
    spr.fillCircle(sunX - 6, sunY, 5, cColor);
    spr.fillCircle(sunX + 6, sunY, 5, cColor);
    spr.fillRect(sunX - 6, sunY, 12, 5, cColor);
  }

  // Icono de la Luna indicando el centro de las horas de oscuridad (aprox 01:30)
  float moonAngle = 1.5 * 15.0 * M_PI / 180.0;
  int moonX = centerX + 105 * sin(moonAngle);
  int moonY = centerY - 105 * cos(moonAngle);
  spr.fillCircle(moonX, moonY, 8, spr.color565(220, 220, 220));
  spr.fillCircle(moonX + 3, moonY - 2, 7, TFT_BLACK); // Sombrear con el color del fondo


  // Calcular ángulos de las agujas
  float secAngle = timeinfo->tm_sec * 6.0 * M_PI / 180.0;
  float minAngle = (timeinfo->tm_min + timeinfo->tm_sec / 60.0) * 6.0 * M_PI / 180.0;
  float hrAngle = (timeinfo->tm_hour + timeinfo->tm_min / 60.0) * 15.0 * M_PI / 180.0;
  
  // Aguja de las horas (24h)
  int hx = centerX + 50 * sin(hrAngle);
  int hy = centerY - 50 * cos(hrAngle);
  spr.drawLine(centerX, centerY, hx, hy, TFT_WHITE);
  spr.drawLine(centerX + 1, centerY, hx + 1, hy, TFT_WHITE);
  spr.drawLine(centerX, centerY + 1, hx, hy + 1, TFT_WHITE);
  
  // Aguja de los minutos
  int mx = centerX + 75 * sin(minAngle);
  int my = centerY - 75 * cos(minAngle);
  spr.drawLine(centerX, centerY, mx, my, spr.color565(200, 200, 200));
  spr.drawLine(centerX + 1, centerY + 1, mx, my, spr.color565(200, 200, 200));
  
  // Aguja de los segundos
  spr.drawLine(centerX, centerY, centerX + 85 * sin(secAngle), centerY - 85 * cos(secAngle), TFT_RED);
  
  // Centro del reloj
  spr.fillCircle(centerX, centerY, 4, TFT_RED);
  


  // CPU temperature on the left side of the clock face
  spr.setTextColor(spr.color565(255, 150, 150), faceColor);
  spr.drawString("CPU", centerX - 45, centerY - 8);
  String cpuStr24 = String((int)temperatureRead());
  spr.drawString(cpuStr24, centerX - 45, centerY + 8);
  int cpuW24 = spr.textWidth(cpuStr24);
  spr.drawCircle(centerX - 45 + cpuW24 / 2 + 5, centerY + 8 - 6, 2, spr.color565(255, 150, 150));

  spr.pushSprite(0, 0);
}

// ─── Animaciones pantalla lunar ──────────────────────────────────────────────

// Estructura para una estrella fugaz
struct ShootingStar {
  float x, y;       // posición cabeza
  float vx, vy;     // velocidad
  int   len;        // longitud estela (px)
  bool  active;
  unsigned long startMs;
  unsigned long durationMs;
};

// Cohete/transbordador cruzando la pantalla
struct Rocket {
  float x, y;
  float vx, vy;
  bool  active;
  unsigned long startMs;
  unsigned long durationMs;
};

// Satélite orbitando (pequeño punto)
struct Satellite {
  float x, y;
  float vx, vy;
  bool  active;
  unsigned long startMs;
  unsigned long durationMs;
};

static ShootingStar mShoot[3];
static Rocket       mRocket;
static Satellite    mSatellite;
static bool         moonAnimInit = false;

static void initMoonAnimations() {
  for (int i = 0; i < 3; i++) {
    mShoot[i].active = false;
  }
  mRocket.active = false;
  mSatellite.active = false;
  moonAnimInit = true;
}

// Pseudo-random basado en millis() + semilla variable
static uint32_t moonRandSeed = 42;
static uint32_t moonRand() {
  moonRandSeed ^= moonRandSeed << 13;
  moonRandSeed ^= moonRandSeed >> 17;
  moonRandSeed ^= moonRandSeed << 5;
  return moonRandSeed;
}

static void updateMoonAnimations(unsigned long now) {
  // Reactivar estrellas fugaces
  for (int i = 0; i < 3; i++) {
    if (!mShoot[i].active) {
      // Esperar un intervalo aleatorio (3-8 s) antes de lanzar otra
      unsigned long wait = 3000 + (moonRand() % 5000);
      if (now - mShoot[i].startMs > wait) {
        // Ángulo: de izquierda-arriba hacia derecha-abajo, ±30°
        // Siempre en la zona de cielo (evitar luna)
        mShoot[i].x  = (float)(moonRand() % 200) + 10.0f;   // 10..210
        mShoot[i].y  = (float)(moonRand() % 60)  + 5.0f;    // 5..65
        float speed  = 3.0f + (moonRand() % 40) * 0.1f;     // 3..7 px/frame
        mShoot[i].vx = speed;
        mShoot[i].vy = speed * (0.3f + (moonRand() % 7) * 0.1f); // pendiente suave
        mShoot[i].len = 12 + (moonRand() % 16);
        mShoot[i].active    = true;
        mShoot[i].startMs   = now;
        mShoot[i].durationMs = 800 + (moonRand() % 600);
      }
    } else {
      // Comprobar si ha terminado (salió de pantalla o timeout)
      if (mShoot[i].x > 240 || mShoot[i].y > 240 ||
          now - mShoot[i].startMs > mShoot[i].durationMs) {
        mShoot[i].active  = false;
        mShoot[i].startMs = now; // reset timer de espera
      }
    }
  }

  // Cohete/transbordador
  if (!mRocket.active) {
    unsigned long wait = 6000 + (moonRand() % 8000); // 6-14 s entre cohetes
    if (now - mRocket.startMs > wait) {
      // Sentido aleatorio: izq->der o der->izq, siempre por zona de cielo
      bool ltr = (moonRand() % 2) == 0;
      mRocket.y  = 10.0f + (moonRand() % 50);         // fila 10..60
      mRocket.x  = ltr ? -20.0f : 260.0f;
      mRocket.vx = ltr ?  2.8f  : -2.8f;
      mRocket.vy = ltr ? 0.4f : -0.4f;
      mRocket.active    = true;
      mRocket.startMs   = now;
      mRocket.durationMs = 25000;
    }
  } else {
    // Avanzar posición
    mRocket.x += mRocket.vx;
    mRocket.y += mRocket.vy;
    if (mRocket.x > 260 || mRocket.x < -20 ||
        now - mRocket.startMs > mRocket.durationMs) {
      mRocket.active  = false;
      mRocket.startMs = now;
    }
  }

  // Satélite
  if (!mSatellite.active) {
    unsigned long wait = 4000 + (moonRand() % 6000); // 4-10 s entre satélites
    if (now - mSatellite.startMs > wait) {
      bool ltr = (moonRand() % 2) == 0;
      mSatellite.y  = 5.0f + (moonRand() % 70);         // fila 5..75
      mSatellite.x  = ltr ? -10.0f : 250.0f;
      mSatellite.vx = ltr ?  1.0f  : -1.0f;
      mSatellite.vy = (moonRand() % 100) / 100.0f - 0.5f; // Ligera inclinación
      mSatellite.active    = true;
      mSatellite.startMs   = now;
      mSatellite.durationMs = 25000;
    }
  } else {
    // Avanzar posición
    mSatellite.x += mSatellite.vx;
    mSatellite.y += mSatellite.vy;
    if (mSatellite.x > 260 || mSatellite.x < -20 ||
        now - mSatellite.startMs > mSatellite.durationMs) {
      mSatellite.active  = false;
      mSatellite.startMs = now;
    }
  }

  // Avanzar posición de estrellas fugaces activas
  for (int i = 0; i < 3; i++) {
    if (mShoot[i].active) {
      mShoot[i].x += mShoot[i].vx;
      mShoot[i].y += mShoot[i].vy;
    }
  }
}

static void drawShootingStars() {
  for (int i = 0; i < 3; i++) {
    if (!mShoot[i].active) continue;
    float hx = mShoot[i].x;
    float hy = mShoot[i].y;
    float dx = -mShoot[i].vx;
    float dy = -mShoot[i].vy;
    float mag = sqrtf(dx * dx + dy * dy);
    if (mag == 0) continue;
    dx /= mag; dy /= mag;

    int len = mShoot[i].len;
    for (int s = 0; s < len; s++) {
      uint8_t brightness = (uint8_t)(255 * (1.0f - (float)s / len));
      uint16_t col = spr.color565(brightness, brightness, brightness);
      int px = (int)(hx + dx * s);
      int py = (int)(hy + dy * s);
      if (px >= 0 && px < 240 && py >= 0 && py < 240)
        spr.drawPixel(px, py, col);
    }
  }
}

// Dibuja un cohete/transbordador grande (píxeles de 2×2, ~28×12 px total)
static void drawRocket(float x, float y, bool leftToRight) {
  int ix = (int)x;
  int iy = (int)y;
  uint16_t white   = spr.color565(255, 255, 255);
  uint16_t ltgray  = spr.color565(210, 210, 210);
  uint16_t gray    = spr.color565(150, 150, 150);
  uint16_t dkgray  = spr.color565(90,  90,  90);
  uint16_t orange  = spr.color565(255, 150,  0);
  uint16_t yellow  = spr.color565(255, 240,  0);
  uint16_t red     = spr.color565(220,  40, 40);
  uint16_t blue    = spr.color565(80,  170, 255);
  uint16_t lblue   = spr.color565(160, 210, 255);

  // Cada "celda lógica" = bloque de 2x2 px
  auto cell = [&](int cx, int cy, uint16_t c) {
    int rx = leftToRight ? ix - cx * 2 : ix + cx * 2;
    int ry = iy + cy * 2;
    for (int dy = 0; dy < 2; dy++)
      for (int ddx = 0; ddx < 2; ddx++) {
        int fx = leftToRight ? rx - ddx : rx + ddx;
        int fy = ry + dy;
        if (fx >= 0 && fx < 240 && fy >= 0 && fy < 240)
          spr.drawPixel(fx, fy, c);
      }
  };

  // Mapa del cohete (columna × fila, 0-indexed), fila 0 = arriba
  // 14 cols × 6 filas lógicas → 28×12 px reales
  //
  //  Fila 0:          _ _ W W _ _ _ A A _ _ _ _ _
  //  Fila 1:        _ W W W W W W W A A W W _ _ _
  //  Fila 2:      W W W W B B W W W W W W G G F F
  //  Fila 3:      _ W W W W W W W A A W W _ _ _ _
  //  Fila 4:          _ _ W W _ _ _ A A _ _ _ _ _
  //
  // W=white, G=gray, A=ltgray, B=blue, F=flame

  // Nariz (punta delantera)
  cell(0, 2, white);
  cell(1, 1, white); cell(1, 2, white); cell(1, 3, white);
  cell(2, 1, ltgray); cell(2, 2, white); cell(2, 3, ltgray);

  // Cuerpo principal
  for (int c = 3; c <= 9; c++) {
    cell(c, 1, ltgray);
    cell(c, 2, white);
    cell(c, 3, ltgray);
  }

  // Ventanilla (cockpit)
  cell(4, 2, lblue);
  cell(5, 2, blue);
  cell(6, 2, lblue);

  // Aleta superior
  cell(7, 0, gray);
  cell(8, 0, gray);
  cell(9, 0, dkgray);

  // Aleta inferior
  cell(7, 4, gray);
  cell(8, 4, gray);
  cell(9, 4, dkgray);

  // Sección motor / cola
  cell(10, 1, gray); cell(10, 2, gray); cell(10, 3, gray);
  cell(11, 1, dkgray); cell(11, 2, dkgray); cell(11, 3, dkgray);

  // Llama animada con parpadeo
  unsigned long t = millis();
  int phase = (t / 70) % 4;
  switch (phase) {
    case 0:
      cell(12, 2, orange);
      cell(13, 2, yellow);
      cell(14, 2, orange);
      break;
    case 1:
      cell(12, 1, orange); cell(12, 2, red);    cell(12, 3, orange);
      cell(13, 2, orange);
      cell(14, 2, yellow);
      break;
    case 2:
      cell(12, 2, yellow);
      cell(13, 1, orange); cell(13, 2, orange); cell(13, 3, orange);
      cell(14, 2, red);
      break;
    case 3:
      cell(12, 1, orange); cell(12, 2, orange); cell(12, 3, orange);
      cell(13, 2, red);
      cell(14, 2, orange);
      break;
  }
}

// ─────────────────────────────────────────────────────────────────────────────

void drawMoonUI(struct tm* timeinfo) {
  if (!moonAnimInit) initMoonAnimations();

  unsigned long now = millis();
  updateMoonAnimations(now);

  spr.fillSprite(TFT_BLACK);
  
  // Dibujar estrellas de fondo animadas (parpadeo)
  static const int stars[][2] = {
    {30, 40}, {70, 25}, {200, 30}, {180, 80}, {40, 150},
    {210, 160}, {60, 200}, {190, 210}, {20, 100}, {220, 110},
    {110, 20}, {140, 220}, {230, 50}, {10, 180}, {90, 215}
  };
  
  for (int i = 0; i < 15; i++) {
    int sx = stars[i][0];
    int sy = stars[i][1];
    float t = now / (400.0 + i * 70.0) + i; 
    uint8_t b = 50 + 205 * (sin(t) + 1.0) / 2.0; 
    
    spr.drawPixel(sx, sy, spr.color565(b, b, b));
    if (i % 3 == 0) {
      uint8_t halfB = b / 2;
      uint16_t haloColor = spr.color565(halfB, halfB, halfB);
      spr.drawPixel(sx+1, sy, haloColor);
      spr.drawPixel(sx-1, sy, haloColor);
      spr.drawPixel(sx, sy+1, haloColor);
      spr.drawPixel(sx, sy-1, haloColor);
    }
  }

  // Estrellas fugaces
  drawShootingStars();

  // Cohete/transbordador
  if (mRocket.active) {
    drawRocket(mRocket.x, mRocket.y, mRocket.vx > 0);
  }

  // Satélite
  if (mSatellite.active) {
    uint8_t pulse = 150 + 105 * (sin(now / 200.0) + 1.0) / 2.0;
    uint16_t satCol = spr.color565(pulse, pulse, 255);
    spr.drawPixel((int)mSatellite.x, (int)mSatellite.y, satCol);
    spr.drawPixel((int)mSatellite.x + 1, (int)mSatellite.y, satCol);
    spr.drawPixel((int)mSatellite.x, (int)mSatellite.y + 1, satCol);
    spr.drawPixel((int)mSatellite.x + 1, (int)mSatellite.y + 1, satCol);
  }

  // ── Luna ──────────────────────────────────────────────────────────────────
  int phase = getMoonPhase(timeinfo->tm_year + 1900, timeinfo->tm_mon + 1, timeinfo->tm_mday);
  
  float fraction = getMoonPhaseFraction(timeinfo->tm_year + 1900, timeinfo->tm_mon + 1, timeinfo->tm_mday);
  int percentage = (int)round((1.0 - cos(fraction * 2.0 * M_PI)) / 2.0 * 100.0);

  String phaseName = "";
  switch(phase) {
    case 0: phaseName = tr("Luna Nueva", "New Moon"); break;
    case 1: phaseName = tr("Creciente Concava", "Waxing Crescent"); break;
    case 2: phaseName = tr("Cuarto Creciente", "First Quarter"); break;
    case 3: phaseName = tr("Creciente Convexa", "Waxing Gibbous"); break;
    case 4: phaseName = tr("Luna Llena", "Full Moon"); break;
    case 5: phaseName = tr("Menguante Convexa", "Waning Gibbous"); break;
    case 6: phaseName = tr("Cuarto Menguante", "Last Quarter"); break;
    case 7: phaseName = tr("Menguante Concava", "Waning Crescent"); break;
  }

  int mX = centerX;
  int mY = centerY - 15;
  int mR = 60;
  uint16_t moonColor = spr.color565(240, 240, 200); 
  uint16_t shadowColor = TFT_BLACK;

  // Dibujar la fase lunar exacta geométricamente (esfera iluminada)
  float k = cos(fraction * 2.0f * M_PI);
  bool isWaxing = (fraction < 0.5f);

  for (int dy = -mR; dy <= mR; dy++) {
    int dx = (int)round(sqrt((float)(mR * mR - dy * dy)));
    if (dx <= 0) continue;
    int y = mY + dy;
    int xLeft = mX - dx;
    int xRight = mX + dx;
    int xTerm = isWaxing ? (mX + (int)round(dx * k)) : (mX - (int)round(dx * k));
    xTerm = constrain(xTerm, xLeft, xRight);

    if (isWaxing) {
      // Creciente: Sombra a la izquierda, luz a la derecha
      if (xTerm > xLeft) {
        spr.drawFastHLine(xLeft, y, xTerm - xLeft, shadowColor);
      }
      if (xRight >= xTerm) {
        spr.drawFastHLine(xTerm, y, xRight - xTerm + 1, moonColor);
      }
    } else {
      // Menguante: Luz a la izquierda, sombra a la derecha
      if (xTerm > xLeft) {
        spr.drawFastHLine(xLeft, y, xTerm - xLeft, moonColor);
      }
      if (xRight >= xTerm) {
        spr.drawFastHLine(xTerm, y, xRight - xTerm + 1, shadowColor);
      }
    }
  }

  // Borde para que se vea la luna nueva y la parte oscura
  spr.drawCircle(mX, mY, mR, spr.color565(100, 100, 100));

  // Posición del terminador en el centro vertical (y = mY)
  int termEquator = isWaxing ? (mX + (int)round(mR * k)) : (mX - (int)round(mR * k));
  termEquator = constrain(termEquator, mX - mR, mX + mR);

  // Dibujar el porcentaje con máximo contraste adaptativo:
  // Parte oscura -> TFT_CYAN, Parte iluminada -> TFT_BLACK (se divide con exactitud en el terminador)
  spr.setTextDatum(MC_DATUM);
  spr.setTextFont(4); // Fuente un poco mas grande
  spr.setTextSize(1);
  String pctStr = String(percentage) + "%";

  if (isWaxing) {
    if (termEquator > 0) {
      spr.setViewport(0, 0, termEquator, 240, false);
      spr.setTextColor(TFT_CYAN);
      spr.drawString(pctStr, mX, mY);
    }
    if (termEquator < 240) {
      spr.setViewport(termEquator, 0, 240 - termEquator, 240, false);
      spr.setTextColor(TFT_BLACK);
      spr.drawString(pctStr, mX, mY);
    }
  } else {
    if (termEquator > 0) {
      spr.setViewport(0, 0, termEquator, 240, false);
      spr.setTextColor(TFT_BLACK);
      spr.drawString(pctStr, mX, mY);
    }
    if (termEquator < 240) {
      spr.setViewport(termEquator, 0, 240 - termEquator, 240, false);
      spr.setTextColor(TFT_CYAN);
      spr.drawString(pctStr, mX, mY);
    }
  }
  spr.resetViewport();

  spr.setTextDatum(MC_DATUM);
  spr.setTextFont(2);
  spr.setTextSize(1);
  spr.setTextColor(TFT_WHITE, TFT_BLACK);
  spr.drawString(phaseName, centerX, centerY + 65);
  
  spr.setTextFont(1);
  spr.setTextSize(1);
  spr.pushSprite(0, 0);
}

void drawWeatherIcon(int x, int y, int type) {
  // type: 0 = sun, 1 = moon, 2 = cloud, 3 = rain
  // 4 = storm day no rain, 5 = storm night no rain
  // 6 = storm day rain, 7 = storm night rain
  if (type == 0) { // Sun
    spr.fillCircle(x, y, 15, TFT_YELLOW);
    float angleOffset = (millis() % 36000) / 50.0; // Rotación: 1 grado cada 50ms
    float extraR = 3.0 * sin((millis() % 2000) / 2000.0 * 2.0 * M_PI); // Latido cíclico de 2 segundos
    for(int i=0; i<8; i++) {
       float a = (i * 45 + angleOffset) * M_PI / 180.0;
       spr.drawLine(x + cos(a)*18, y + sin(a)*18, x + cos(a)*(24 + extraR), y + sin(a)*(24 + extraR), TFT_YELLOW);
    }
  } else if (type == 1) { // Moon
    spr.fillCircle(x, y, 14, spr.color565(220, 220, 220));
    spr.fillCircle(x + 6, y - 4, 11, TFT_BLACK);
  } else if (type >= 2) {
    int cx = x + 8 * sin((millis() % 4000) / 4000.0 * 2.0 * M_PI); // Desplazamiento lateral, ciclo de 4s
    uint16_t cColor = (type == 2) ? spr.color565(180, 180, 180) : spr.color565(100, 100, 100);
    int yOffset = (type == 2) ? 4 : 0;

    // Draw background (sun or moon) for storm
    if (type == 4 || type == 6) {
      spr.fillCircle(cx + 12, y - 10 + yOffset, 8, TFT_YELLOW);
    } else if (type == 5 || type == 7) {
      spr.fillCircle(cx + 12, y - 10 + yOffset, 8, spr.color565(220, 220, 220));
      spr.fillCircle(cx + 16, y - 12 + yOffset, 6, TFT_BLACK);
    }

    auto drawSingleCloud = [&](float cloudX, float cloudY, uint16_t color, float scale) {
      if (scale <= 0.05f) return;
      int r1 = (int)(12.0f * scale);
      int r2 = (int)(10.0f * scale);
      int w = (int)(24.0f * scale);
      int h = (int)(10.0f * scale);
      int xOff = (int)(12.0f * scale);
      int yOff = (int)(5.0f * scale);
      spr.fillCircle((int)cloudX, (int)cloudY - yOff, r1, color);
      spr.fillCircle((int)cloudX - xOff, (int)cloudY, r2, color);
      spr.fillCircle((int)cloudX + xOff, (int)cloudY, r2, color);
      spr.fillRect((int)cloudX - xOff, (int)cloudY, w + 1, h + 1, color);
    };

    uint16_t extraCol1 = (type == 2) ? spr.color565(140, 140, 140) : spr.color565(70, 70, 70);
    uint16_t extraCol2 = (type == 2) ? spr.color565(200, 200, 200) : spr.color565(130, 130, 130);

    // Nube extra trasera (aparece y desaparece)
    float phase1 = (millis() % 3500) / 3500.0f;
    float scale1 = sin(phase1 * M_PI) * 0.6f;
    drawSingleCloud(x - 20 + (phase1 * 40.0f), y + yOffset - 6, extraCol1, scale1);

    // Nube principal
    drawSingleCloud(cx, y + yOffset, cColor, 1.0f);

    // Nube extra delantera (aparece y desaparece)
    float phase2 = (millis() % 4500) / 4500.0f;
    float scale2 = sin(phase2 * M_PI) * 0.5f;
    drawSingleCloud(x + 20 - (phase2 * 40.0f), y + yOffset + 4, extraCol2, scale2);

    // Draw rain
    if (type == 3 || type == 6 || type == 7) {
      int rainOffset = (millis() % 1000) / 100;
      uint16_t rColor = spr.color565(0, 150, 255);
      spr.drawLine(cx - 10, y + 10 + rainOffset, cx - 12, y + 14 + rainOffset, rColor);
      spr.drawLine(cx, y + 10 + rainOffset, cx - 2, y + 14 + rainOffset, rColor);
      spr.drawLine(cx + 10, y + 10 + rainOffset, cx + 8, y + 14 + rainOffset, rColor);
    }

    // Draw lightning
    if (type >= 4 && type <= 7) {
      if ((millis() % 1500) < 300) {
        uint16_t bColor = TFT_YELLOW;
        spr.fillTriangle(cx - 2, y + 8, cx + 4, y + 8, cx, y + 16, bColor);
        spr.fillTriangle(cx, y + 14, cx + 6, y + 14, cx - 4, y + 24, bColor);
      }
    }
  }
}

void drawWeatherUI(struct tm* timeinfo) {
  spr.fillSprite(TFT_BLACK);
  
  WeatherData cw;
  if (dataMutex != NULL) {
    xSemaphoreTake(dataMutex, portMAX_DELAY);
    cw = currentWeather;
    xSemaphoreGive(dataMutex);
  } else {
    cw = currentWeather;
  }
  
  if (!cw.valid) {
    spr.setTextDatum(MC_DATUM);
    spr.setTextColor(TFT_RED, TFT_BLACK);
    spr.setTextFont(2);
    spr.setTextSize(1);
    spr.drawString(tr("Sin datos del tiempo", "No weather data"), centerX, centerY);

    spr.pushSprite(0, 0);
    return;
  }
  
  spr.setTextDatum(MC_DATUM);
  
  spr.setTextFont(2);
  spr.setTextSize(1);
  spr.setTextColor(spr.color565(150, 200, 255), TFT_BLACK);
  spr.drawString(cw.ubi, centerX, 25);
  
  // Icon logic
  int iconType = 0;
  if (cw.weather_code == 95 || cw.weather_code == 96 || cw.weather_code == 99) {
    bool hasRain = (cw.prec > 0.0 || cw.weather_code == 96 || cw.weather_code == 99);
    if (cw.is_day) {
      iconType = hasRain ? 6 : 4; // Storm day (rain/no-rain)
    } else {
      iconType = hasRain ? 7 : 5; // Storm night (rain/no-rain)
    }
  } else if (cw.weather_code >= 51 && cw.weather_code <= 86) {
    iconType = 3; // Rain / Snow
  } else if (cw.weather_code >= 1 && cw.weather_code <= 48) {
    iconType = 2; // Cloud / Fog
  } else {
    iconType = cw.is_day ? 0 : 1; // Sun or Moon
  }
  
  drawWeatherIcon(centerX, centerY - 40, iconType);
  
  uint16_t tempColor;
  if (cw.ta <= 5.0) tempColor = TFT_WHITE;
  else if (cw.ta <= 15.0) tempColor = spr.color565(100, 200, 255); // Azul claro
  else if (cw.ta <= 25.0) tempColor = TFT_YELLOW;
  else if (cw.ta <= 35.0) tempColor = TFT_ORANGE;
  else tempColor = TFT_RED;

  spr.setTextFont(4); // 26px font
  spr.setTextSize(2);
  spr.setTextColor(tempColor, TFT_BLACK);
  String taStr = String(cw.ta, 1);
  spr.drawString(taStr, centerX, centerY + 25);
  int taWidth = spr.textWidth(taStr);
  spr.drawCircle(centerX + taWidth / 2 + 8, centerY + 25 - 18, 4, tempColor);
  spr.drawCircle(centerX + taWidth / 2 + 8, centerY + 25 - 18, 3, tempColor);
  
  // Mostrar max y min a los lados (centradas verticalmente en el centro de la pantalla redonda)
  spr.setTextFont(2);
  spr.setTextSize(1);
  
  String taminStr = String(cw.tamin, 1);
  spr.setTextColor(TFT_CYAN, TFT_BLACK);
  spr.drawString(taminStr, centerX - 95, centerY + 40);
  int taminWidth = spr.textWidth(taminStr);
  spr.drawCircle(centerX - 95 + taminWidth / 2 + 5, centerY + 40 - 6, 2, TFT_CYAN);
  
  String tamaxStr = String(cw.tamax, 1);
  spr.setTextColor(TFT_ORANGE, TFT_BLACK);
  spr.drawString(tamaxStr, centerX + 95, centerY + 10);
  int tamaxWidth = spr.textWidth(tamaxStr);
  spr.drawCircle(centerX + 95 + tamaxWidth / 2 + 5, centerY + 10 - 6, 2, TFT_ORANGE);
  
  spr.setTextFont(2);
  spr.setTextSize(1);
  spr.setTextColor(TFT_WHITE, TFT_BLACK);
  String extra = tr("HR: ", "RH: ") + String(cw.hr, 0) + "%";
  spr.drawString(extra, centerX, centerY + 60);
  
  int wY = centerY + 80;
  String windStr = String(cw.vv * 3.6, 1) + " km/h";
  spr.drawString(windStr, centerX + 20, wY);

  float windRad = (cw.dv + 90.0) * M_PI / 180.0;
  int aX = centerX - 45; 
  int aY = wY;
  int aR = 8; 
  int tipX = aX + aR * cos(windRad);
  int tipY = aY + aR * sin(windRad);
  int backX = aX - aR * cos(windRad);
  int backY = aY - aR * sin(windRad);
  
  spr.drawLine(backX, backY, tipX, tipY, spr.color565(150, 200, 255));
  float headRad1 = windRad + M_PI * 0.75;
  float headRad2 = windRad - M_PI * 0.75;
  spr.drawLine(tipX, tipY, tipX + 4 * cos(headRad1), tipY + 4 * sin(headRad1), spr.color565(150, 200, 255));
  spr.drawLine(tipX, tipY, tipX + 4 * cos(headRad2), tipY + 4 * sin(headRad2), spr.color565(150, 200, 255));
  
  // Dibujar puntos cardinales
  spr.setTextFont(1);
  spr.setTextColor(TFT_LIGHTGREY, TFT_BLACK);
  spr.drawString(tr("N", "N"), aX, aY - 14);
  spr.drawString(tr("S", "S"), aX, aY + 14);
  spr.drawString(tr("E", "E"), aX + 14, aY);
  spr.drawString(tr("O", "W"), aX - 14, aY);

  if (cw.prec > 0) {
    spr.setTextColor(spr.color565(0, 200, 255), TFT_BLACK);
    spr.drawString(tr("Prec: ", "Rain: ") + String(cw.prec, 1) + "mm", centerX, centerY + 100);
  }
  
  spr.setTextFont(1);
  spr.setTextSize(1);
  spr.pushSprite(0, 0);
}

void drawGhostPlane() {
  static int ghostDesign = 0;
  static bool designSelected = false;
  
  if (!ghostActive) {
    designSelected = false;
  } else if (ghostActive && !designSelected) {
    ghostDesign = esp_random() % 2;
    designSelected = true;
  }

  // Draw trail
  for (int i = 0; i < ghostTrail.size(); i++) {
    float angle = 0;
    if (i + 1 < ghostTrail.size()) {
      angle = atan2(ghostTrail[i+1].y - ghostTrail[i].y, ghostTrail[i+1].x - ghostTrail[i].x);
    } else if (i > 0) {
      angle = atan2(ghostTrail[i].y - ghostTrail[i-1].y, ghostTrail[i].x - ghostTrail[i-1].x);
    } else {
      angle = atan2(ghostVy, ghostVx);
    }
    
    float pAngle = angle + M_PI / 2.0;
    
    if (ghostDesign == 0) {
      int offsetX = 3.5 * cos(pAngle);
      int offsetY = 3.5 * sin(pAngle);
      spr.fillCircle((int)ghostTrail[i].x + offsetX, (int)ghostTrail[i].y + offsetY, 1, TFT_WHITE);
      spr.fillCircle((int)ghostTrail[i].x - offsetX, (int)ghostTrail[i].y - offsetY, 1, TFT_WHITE);
    } else {
      int off1X = 5.0 * cos(pAngle);
      int off1Y = 5.0 * sin(pAngle);
      int off2X = 10.0 * cos(pAngle);
      int off2Y = 10.0 * sin(pAngle);
      spr.fillCircle((int)ghostTrail[i].x + off1X, (int)ghostTrail[i].y + off1Y, 1, TFT_WHITE);
      spr.fillCircle((int)ghostTrail[i].x - off1X, (int)ghostTrail[i].y - off1Y, 1, TFT_WHITE);
      spr.fillCircle((int)ghostTrail[i].x + off2X, (int)ghostTrail[i].y + off2Y, 1, TFT_WHITE);
      spr.fillCircle((int)ghostTrail[i].x - off2X, (int)ghostTrail[i].y - off2Y, 1, TFT_WHITE);
    }
  }
  
  if (ghostActive) {
    // Draw the plane
    float angle = atan2(ghostVy, ghostVx);
    int px = (int)ghostX;
    int py = (int)ghostY;
    
    float c_rad = cos(angle);
    float s_rad = sin(angle);
    
    auto rotate = [&](float x, float y, int& outX, int& outY) {
      outX = px + (x * c_rad - y * s_rad);
      outY = py + (x * s_rad + y * c_rad);
    };

    if (ghostDesign == 0) {
      int noseX, noseY, backRX, backRY, backLX, backLY;
      rotate(12, 0, noseX, noseY);
      rotate(-14, -2, backRX, backRY);
      rotate(-14, 2, backLX, backLY);

      int wingRootX, wingRootY, wingLX, wingLY, wingRX, wingRY;
      rotate(2, 0, wingRootX, wingRootY);
      rotate(-4, 12, wingLX, wingLY);
      rotate(-4, -12, wingRX, wingRY);

      int tailRootX, tailRootY, tailLX, tailLY, tailRX, tailRY;
      rotate(-8, 0, tailRootX, tailRootY);
      rotate(-13, 5, tailLX, tailLY);
      rotate(-13, -5, tailRX, tailRY);

      spr.fillTriangle(noseX, noseY, backRX, backRY, backLX, backLY, TFT_WHITE);
      spr.fillTriangle(wingRootX, wingRootY, wingLX, wingLY, wingRX, wingRY, TFT_WHITE);
      spr.fillTriangle(tailRootX, tailRootY, tailLX, tailLY, tailRX, tailRY, TFT_WHITE);
    } else {
      int noseX, noseY, backRX, backRY, backLX, backLY;
      rotate(15, 0, noseX, noseY);
      rotate(-16, -3, backRX, backRY);
      rotate(-16, 3, backLX, backLY);

      int wingRootX, wingRootY, wingLX, wingLY, wingRX, wingRY;
      rotate(4, 0, wingRootX, wingRootY);
      rotate(-6, 16, wingLX, wingLY);
      rotate(-6, -16, wingRX, wingRY);
      
      int tailRootX, tailRootY, tailLX, tailLY, tailRX, tailRY;
      rotate(-10, 0, tailRootX, tailRootY);
      rotate(-15, 6, tailLX, tailLY);
      rotate(-15, -6, tailRX, tailRY);

      spr.fillTriangle(noseX, noseY, backRX, backRY, backLX, backLY, TFT_WHITE);
      spr.fillTriangle(wingRootX, wingRootY, wingLX, wingLY, wingRX, wingRY, TFT_WHITE);
      spr.fillTriangle(tailRootX, tailRootY, tailLX, tailLY, tailRX, tailRY, TFT_WHITE);
      
      int eInL_X, eInL_Y, eInR_X, eInR_Y;
      rotate(-2, 5, eInL_X, eInL_Y);
      rotate(-2, -5, eInR_X, eInR_Y);
      spr.fillCircle(eInL_X, eInL_Y, 2, TFT_LIGHTGREY);
      spr.fillCircle(eInR_X, eInR_Y, 2, TFT_LIGHTGREY);
      
      int eOutL_X, eOutL_Y, eOutR_X, eOutR_Y;
      rotate(-4, 10, eOutL_X, eOutL_Y);
      rotate(-4, -10, eOutR_X, eOutR_Y);
      spr.fillCircle(eOutL_X, eOutL_Y, 1, TFT_LIGHTGREY);
      spr.fillCircle(eOutR_X, eOutR_Y, 1, TFT_LIGHTGREY);
    }
  }
}

void drawArtificialHorizon() {
  spr.fillSprite(TFT_BLACK);
  std::vector<Airplane> localPlanes;
  if (dataMutex != NULL) {
    xSemaphoreTake(dataMutex, portMAX_DELAY);
    localPlanes = planes;
    xSemaphoreGive(dataMutex);
  } else {
    localPlanes = planes;
  }

  float minDist = 999999;
  Airplane* target = nullptr;
  for (int i=0; i<localPlanes.size(); i++) {
    if (localPlanes[i].distanceKm < minDist) {
      minDist = localPlanes[i].distanceKm;
      target = &localPlanes[i];
    }
  }

  // Fake pitch and roll animation to make it look alive
  float roll = sin(millis() / 1500.0) * 15.0 * M_PI / 180.0; // +/- 15 degrees
  int pitchOffset = sin(millis() / 800.0) * 15; // +/- 15 pixels

  spr.fillSprite(spr.color565(50, 150, 255)); // Sky background
  
  // Calculate ground polygon based on roll and pitch
  int yL = centerY + pitchOffset + sin(roll) * 120;
  int yR = centerY + pitchOffset - sin(roll) * 120;
  
  // Ground
  spr.fillTriangle(0, yL, 240, yR, 0, 240, spr.color565(139, 69, 19));
  spr.fillTriangle(240, yR, 0, 240, 240, 240, spr.color565(139, 69, 19));
  // Horizon Line
  spr.drawLine(0, yL, 240, yR, TFT_WHITE);
  
  // Center Crosshair
  spr.drawLine(centerX - 40, centerY, centerX - 10, centerY, TFT_GREEN);
  spr.drawLine(centerX + 10, centerY, centerX + 40, centerY, TFT_GREEN);
  spr.drawLine(centerX - 40, centerY, centerX - 40, centerY + 10, TFT_GREEN);
  spr.drawLine(centerX + 40, centerY, centerX + 40, centerY + 10, TFT_GREEN);
  spr.fillCircle(centerX, centerY, 2, TFT_GREEN);

  spr.setTextDatum(MC_DATUM);

  if (target != nullptr) {
    String altStr = "";
    String altLabel = "";
    if (pref_units == "ft") {
      altStr = String((int)(target->altitude * 3.28084));
      altLabel = "ALT (FT)";
    } else {
      altStr = String((int)target->altitude);
      altLabel = "ALT (M)";
    }
    
    // Altitude
    spr.setTextSize(1);
    spr.setTextColor(TFT_WHITE, spr.color565(50, 150, 255));
    spr.drawString(altLabel, 40, centerY - 30);
    spr.setTextSize(2);
    spr.setTextColor(TFT_GREEN, spr.color565(50, 150, 255));
    spr.drawString(altStr, 40, centerY - 15);
    
    // Speed
    String spdStr = String((int)target->velocity);
    spr.setTextSize(1);
    spr.setTextColor(TFT_WHITE, spr.color565(50, 150, 255));
    spr.drawString("SPD (KM/H)", 200, centerY - 30);
    spr.setTextSize(2);
    spr.setTextColor(TFT_GREEN, spr.color565(50, 150, 255));
    spr.drawString(spdStr, 200, centerY - 15);
    
    // Heading
    spr.setTextSize(1);
    spr.setTextColor(TFT_WHITE, spr.color565(50, 150, 255));
    spr.drawString("HDG", centerX, 10);
    spr.setTextSize(2);
    spr.setTextColor(TFT_GREEN, spr.color565(50, 150, 255));
    spr.drawString(String((int)target->heading), centerX, 25);
    
    // Callsign
    spr.setTextSize(2);
    spr.setTextColor(TFT_GREEN, spr.color565(139, 69, 19));
    spr.drawString(target->callsign, centerX, 200);
  } else {
    spr.setTextSize(2);
    spr.setTextColor(TFT_GREEN, spr.color565(139, 69, 19));
    spr.drawString("NO TARGET", centerX, 200);
  }
  
  spr.pushSprite(0, 0);
}


void drawISS() {
  spr.fillSprite(TFT_BLACK);

  // ── Título ────────────────────────────────────────────────────────────────
  spr.setTextDatum(MC_DATUM);
  spr.setTextFont(1); // Set explicit default font
  spr.setTextColor(spr.color565(0, 200, 255));
  spr.setTextSize(2);
  spr.drawString("ISS TRACKER", centerX, 26);

  // ── Mapa mundial centrado ─────────────────────────────────────────────────
  int mapX = centerX - (WORLD_MAP_WIDTH / 2);
  int mapY = centerY - (WORLD_MAP_HEIGHT / 2);

  spr.drawBitmap(mapX, mapY, world_map_bitmap, WORLD_MAP_WIDTH, WORLD_MAP_HEIGHT, spr.color565(0, 100, 0));

  // ── Órbita teórica de la ISS ──────────────────────────────────────────────
  if (iss_lat != 0.0) {
    // La inclinación de la ISS es aprox 51.6 grados
    float val = asin(constrain(iss_lat / 51.6, -1.0, 1.0));
    float phase;
    // Determinar si es nodo ascendente o descendente comparando con la última lectura
    if (iss_lat >= iss_last_lat) {
      phase = (iss_lon * M_PI / 180.0) - val;
    } else {
      phase = (iss_lon * M_PI / 180.0) - (M_PI - val);
    }

    uint16_t orbitColor = spr.color565(80, 80, 80);
    for (int x = 0; x < WORLD_MAP_WIDTH; x++) {
      if (x % 3 == 0) { // Línea punteada
        float l_lon = (x / (float)WORLD_MAP_WIDTH) * 360.0 - 180.0;
        float l_lat = 51.6 * sin((l_lon * M_PI / 180.0) - phase);
        int px = mapX + x;
        int py = mapY + ((90.0 - l_lat) / 180.0) * WORLD_MAP_HEIGHT;
        spr.fillCircle(px, py, 1, orbitColor);
      }
    }
  }

  // Posición del usuario (punto verde)
  int hX = (int)(mapX + ((pref_lon + 180.0) / 360.0) * WORLD_MAP_WIDTH);
  int hY = (int)(mapY + ((90.0 - pref_lat) / 180.0) * WORLD_MAP_HEIGHT);
  spr.fillCircle(hX, hY, 3, TFT_GREEN);

  // Posición de la ISS en el mapa
  int iX = (int)(mapX + ((iss_lon + 180.0) / 360.0) * WORLD_MAP_WIDTH);
  int iY = (int)(mapY + ((90.0 - iss_lat) / 180.0) * WORLD_MAP_HEIGHT);

  // ── Silueta ISS en su posición del mapa ──────────────────────────────────
  // Tamaño: truss de 24 px, paneles de 5×4 px. Centro = (iX, iY)
  uint16_t silver = spr.color565(210, 210, 220);
  uint16_t gold   = spr.color565(220, 185,  30);
  uint16_t dkgold = spr.color565(130, 100,  10);
  uint16_t lgray  = spr.color565(180, 180, 190);
  uint16_t cyan   = spr.color565(0,   210, 255);

  // Halo pulsante animado
  unsigned long now_ms = millis();
  uint8_t glow = (uint8_t)(40 + 40 * sin(now_ms / 600.0));
  uint16_t glowCol = spr.color565(0, glow, glow + 40);
  spr.drawCircle(iX, iY, 10, glowCol);

  // Truss horizontal
  spr.drawLine(iX - 12, iY, iX + 12, iY, silver);
  spr.drawLine(iX - 12, iY + 1, iX + 12, iY + 1, silver);

  // Módulo central (body)
  spr.fillRect(iX - 5, iY - 3, 10, 7, lgray);
  spr.drawRect(iX - 5, iY - 3, 10, 7, silver);
  // Ventanilla
  spr.fillRect(iX - 2, iY - 1, 4, 3, cyan);

  // Panel solar izquierdo superior
  spr.fillRect(iX - 12, iY - 5, 6, 4, gold);
  spr.drawRect(iX - 12, iY - 5, 6, 4, dkgold);
  // Panel solar izquierdo inferior
  spr.fillRect(iX - 12, iY + 2, 6, 4, gold);
  spr.drawRect(iX - 12, iY + 2, 6, 4, dkgold);

  // Panel solar derecho superior
  spr.fillRect(iX + 6,  iY - 5, 6, 4, gold);
  spr.drawRect(iX + 6,  iY - 5, 6, 4, dkgold);
  // Panel solar derecho inferior
  spr.fillRect(iX + 6,  iY + 2, 6, 4, gold);
  spr.drawRect(iX + 6,  iY + 2, 6, 4, dkgold);

  // ── Coordenadas y distancia ───────────────────────────────────────────────
  float dy_d = iss_lat - pref_lat;
  float dx_d = iss_lon - pref_lon;
  float dist  = sqrt(dx_d * dx_d + dy_d * dy_d) * 111.0;

  spr.setTextSize(1);
  spr.setTextColor(spr.color565(160, 160, 160));
  char coordBuf[32];
  snprintf(coordBuf, sizeof(coordBuf), "%.1f%c %.1f%c  %.0fkm",
           fabs(iss_lat), iss_lat >= 0 ? 'N' : 'S',
           fabs(iss_lon), iss_lon >= 0 ? 'E' : 'W',
           dist);
  spr.drawString(coordBuf, centerX, 197);

  // ── Próximo paso visible ───────────────────────────────────────────────────
  if (pref_n2yo_key == "") {
    spr.setTextColor(spr.color565(100, 100, 100));
    spr.drawString(tr("Configura n2yo key", "Set n2yo key"), centerX, 210);
    spr.drawString(tr("para ver proximos pasos", "to see next passes"), centerX, 221);
  } else if (iss_next_pass_time == 0) {
    spr.setTextColor(spr.color565(100, 150, 100));
    spr.drawString(tr("Buscando paso...", "Looking for pass..."), centerX, 212);
  } else if (iss_next_pass_time == -1) {
    spr.setTextColor(spr.color565(130, 130, 130));
    spr.drawString(tr("No visible en 2 dias", "Not visible in 2 days"), centerX, 212);
  } else {
    // Calcular segundos hasta el paso (convertir timestamp UTC a local)
    struct tm now_tm;
    long secsLeft = 0;
    if (getLocalTime(&now_tm, 10)) {
      time_t local_unix = mktime(&now_tm);
      time_t now_utc    = local_unix; // mktime() already honours the POSIX TZ -> UTC epoch
      secsLeft = (long)iss_next_pass_time - (long)now_utc;
    }

    if (secsLeft <= 0) {
      // Ya pasó o está pasando ahora
      spr.setTextColor(spr.color565(0, 255, 100));
      spr.drawString(tr(">> VISIBLE AHORA! <<", ">> VISIBLE NOW! <<"), centerX, 208);
      char elBuf[24];
      snprintf(elBuf, sizeof(elBuf), tr("Elev max %d", "Max elev %d").c_str(),
               iss_next_pass_max_el);
      spr.setTextColor(TFT_WHITE);
      spr.drawString(elBuf, centerX, 220);
    } else {
      // Formatear tiempo restante
      char timeBuf[32];
      long h = secsLeft / 3600;
      long m = (secsLeft % 3600) / 60;
      if (h > 0)
        snprintf(timeBuf, sizeof(timeBuf), tr("Prox paso: %ldh %ldm", "Next pass: %ldh %ldm").c_str(), h, m);
      else
        snprintf(timeBuf, sizeof(timeBuf), tr("Prox paso: %ldmin", "Next pass: %ldmin").c_str(), m);

      spr.setTextColor(spr.color565(80, 200, 255));
      spr.drawString(timeBuf, centerX, 208);

      char elBuf[32];
      snprintf(elBuf, sizeof(elBuf), tr("Elev %d  Dur %ds", "Elev %d  Dur %ds").c_str(),
               iss_next_pass_max_el, iss_next_pass_duration);
      spr.setTextColor(spr.color565(180, 180, 180));
      spr.drawString(elBuf, centerX, 220);
    }
  }

  spr.pushSprite(0, 0);

}



void drawSunArc(struct tm* timeinfo) {
  spr.fillSprite(TFT_BLACK);
  
  spr.setTextFont(1);
  spr.setTextDatum(MC_DATUM);
  spr.setTextColor(TFT_ORANGE);
  spr.setTextSize(2);
  spr.drawString(tr("SOL Y LUNA", "SUN & MOON"), centerX, 35);
  
  int r = 80;
  int hX = centerX;
  int hY = centerY + 15;

  // Draw Day Arc (top half)
  for(int a=180; a<=360; a+=2) {
    float rad = a * M_PI / 180.0;
    spr.drawPixel(centerX + cos(rad)*r, hY + sin(rad)*r, TFT_DARKGREY);
  }
  // Draw Night Arc (bottom half)
  for(int a=0; a<180; a+=2) {
    float rad = a * M_PI / 180.0;
    spr.drawPixel(centerX + cos(rad)*r, hY + sin(rad)*r, spr.color565(0, 0, 100));
  }

  // Eje vertical de referencia (Cenit / 90°)
  for (int y = hY - r; y < hY - 3; y += 4) {
    spr.drawPixel(hX, y, spr.color565(80, 80, 110));
  }

  // Eje 1: Horizonte (eje horizontal de referencia)
  spr.drawLine(centerX - 90, hY, centerX + 90, hY, spr.color565(180, 100, 30));
  spr.drawLine(centerX - 90, hY + 1, centerX + 90, hY + 1, spr.color565(130, 60, 10));
  
  if (sunriseTimeStr != "--:--" && sunsetTimeStr != "--:--") {
    int sr_h = sunriseTimeStr.substring(0, 2).toInt();
    int sr_m = sunriseTimeStr.substring(3, 5).toInt();
    int ss_h = sunsetTimeStr.substring(0, 2).toInt();
    int ss_m = sunsetTimeStr.substring(3, 5).toInt();
    int sr_mins = sr_h * 60 + sr_m;
    int ss_mins = ss_h * 60 + ss_m;
    int now_mins = timeinfo->tm_hour * 60 + timeinfo->tm_min;
    
    if (now_mins >= sr_mins && now_mins <= ss_mins) {
      sun_progress = ((float)(now_mins - sr_mins) / (float)(ss_mins - sr_mins)) * 0.5;
    } else {
      int night_elapsed = (now_mins > ss_mins) ? (now_mins - ss_mins) : ((1440 - ss_mins) + now_mins);
      int night_total = (1440 - ss_mins) + sr_mins;
      sun_progress = 0.5 + ((float)night_elapsed / (float)night_total) * 0.5;
    }
  }

  // Calculate Sun position (sun_progress goes from 0.0 to 1.0)
  float sun_angle = 180.0 + (sun_progress * 360.0);
  if (sun_angle > 360.0) sun_angle -= 360.0;
  
  float sun_rad = sun_angle * M_PI / 180.0;
  int sx = centerX + cos(sun_rad)*r;
  int sy = hY + sin(sun_rad)*r;

  // Ángulo del sol respecto al horizonte
  float horizon_angle = asin(constrain(-sin(sun_rad), -1.0f, 1.0f)) * 180.0 / M_PI;
  char angBuf[16];
  if (horizon_angle >= 0) {
    snprintf(angBuf, sizeof(angBuf), "+%.1f", horizon_angle);
  } else {
    snprintf(angBuf, sizeof(angBuf), "%.1f", horizon_angle);
  }
  uint16_t angColor = (horizon_angle >= 0) ? spr.color565(255, 220, 100) : spr.color565(130, 180, 255);

  // Eje 2: Rayo desde el centro del horizonte hacia la posición del sol
  // Solo se dibuja cuando el sol está sobre el horizonte
  bool sunAboveHorizon = (horizon_angle >= 0);
  if (sunAboveHorizon) {
    spr.drawLine(hX, hY, sx, sy, angColor);
  }

  // Arco representativo del ángulo formado entre el horizonte y el eje del sol
  float aStart = 0, aEnd = 0;
  if (sun_angle >= 180.0f && sun_angle <= 270.0f) {
    aStart = 180.0f; aEnd = sun_angle;
  } else if (sun_angle > 270.0f && sun_angle <= 360.0f) {
    aStart = sun_angle; aEnd = 360.0f;
  } else if (sun_angle >= 0.0f && sun_angle <= 90.0f) {
    aStart = 0.0f; aEnd = sun_angle;
  } else {
    aStart = sun_angle; aEnd = 180.0f;
  }

  for (int ra = 18; sunAboveHorizon && ra <= 20; ra++) {
    for (float a = aStart; a <= aEnd; a += 1.5f) {
      float rad = a * M_PI / 180.0f;
      spr.drawPixel(hX + (int)round(cos(rad) * ra), hY + (int)round(sin(rad) * ra), angColor);
    }
  }

  // Punto observador en el vértice de los dos ejes
  spr.fillCircle(hX, hY, 3, TFT_WHITE);
  spr.drawCircle(hX, hY, 3, spr.color565(180, 180, 180));

  spr.setTextColor(TFT_YELLOW);
  spr.setTextSize(1);
  if (sun_progress >= 0.5 && sunriseTimeStr != "--:--") {
    int sr_h = sunriseTimeStr.substring(0, 2).toInt();
    int sr_m = sunriseTimeStr.substring(3, 5).toInt();
    int sr_mins = sr_h * 60 + sr_m;
    int now_mins = timeinfo->tm_hour * 60 + timeinfo->tm_min;
    int remaining_mins = (sr_mins >= now_mins) ? (sr_mins - now_mins) : (1440 - now_mins + sr_mins);
    char buf[30];
    sprintf(buf, "Faltan: %dh %dm", remaining_mins / 60, remaining_mins % 60);
    spr.drawString(String(buf), centerX, centerY + 45);
  } else {
    spr.drawString("Zenit: " + solarNoonTimeStr, centerX, centerY + 45);
  }

  String angStr = tr("Angulo: ", "Angle: ") + String(angBuf);
  spr.setTextColor(angColor);
  spr.drawString(angStr, centerX, centerY - 25);
  int angW = spr.textWidth(angStr);
  spr.drawCircle(centerX + angW / 2 + 3, (centerY - 25) - 3, 1, angColor);
  
  // Calculate Moon position based on Sun and Phase
  float moon_fraction = getMoonPhaseFraction(timeinfo->tm_year + 1900, timeinfo->tm_mon + 1, timeinfo->tm_mday);
  float moon_angle = sun_angle - (moon_fraction * 360.0);
  if (moon_angle < 0.0) moon_angle += 360.0;
  
  float moon_rad = moon_angle * M_PI / 180.0;
  int mx = centerX + cos(moon_rad)*r;
  int my = centerY + 15 + sin(moon_rad)*r;
  
  // Draw Moon
  int phase = getMoonPhase(timeinfo->tm_year + 1900, timeinfo->tm_mon + 1, timeinfo->tm_mday);
  spr.fillCircle(mx, my, 7, TFT_LIGHTGREY);
  
  uint16_t shadowColor = TFT_BLACK;
  switch(phase) {
    case 0: spr.fillCircle(mx, my, 7, shadowColor); break;
    case 1: spr.fillCircle(mx - 3, my, 7, shadowColor); break;
    case 2: spr.fillRect(mx - 7, my - 7, 7, 14, shadowColor); break;
    case 3: spr.fillCircle(mx - 6, my, 7, shadowColor); break;
    case 4: break; // Full
    case 5: spr.fillCircle(mx + 6, my, 7, shadowColor); break;
    case 6: spr.fillRect(mx, my - 7, 7, 14, shadowColor); break;
    case 7: spr.fillCircle(mx + 3, my, 7, shadowColor); break;
  }
  
  spr.drawCircle(mx, my, 7, TFT_WHITE);
  
  // Draw Sun with intensity based on height
  float elevation = -sin(sun_rad);
  
  uint16_t nightFill = spr.color565(40, 40, 40);
  uint16_t nightStroke = spr.color565(70, 70, 70);
  
  float pos_elev = elevation > 0 ? elevation : 0;
  uint8_t day_r = 255;
  uint8_t day_g = 64 + (uint8_t)(191.0 * pos_elev);
  uint8_t day_b = (uint8_t)(200.0 * pos_elev);
  uint16_t dayFill = spr.color565(day_r, day_g, day_b);
  uint16_t dayStroke = spr.color565(255, 128 + (uint8_t)(127.0 * pos_elev), 0);
  
  // Draw Night Sun (full circle)
  spr.fillCircle(sx, sy, 8, nightFill);
  spr.drawCircle(sx, sy, 10, nightStroke);
  
  // Overwrite with Day Sun for the part above the horizon
  int horizonY = centerY + 15;
  for (int dy = -8; dy <= 8; dy++) {
    if (sy + dy <= horizonY) {
      int dx = round(sqrt(64 - dy * dy));
      spr.drawFastHLine(sx - dx, sy + dy, dx * 2 + 1, dayFill);
    }
  }
  for (int a = 0; a < 360; a++) {
    float rad = a * M_PI / 180.0;
    int px = sx + round(10 * cos(rad));
    int py = sy + round(10 * sin(rad));
    if (py <= horizonY) {
      spr.drawPixel(px, py, dayStroke);
    }
  }
  
  // Draw times at the very end so they are always on top
  spr.setTextSize(1);
  spr.setTextColor(TFT_WHITE);
  spr.drawString(sunriseTimeStr, centerX - 80, centerY + 25);
  spr.drawString(sunsetTimeStr, centerX + 80, centerY + 25);

  // Daylight duration calculation
  if (sunriseTimeStr != "--:--" && sunsetTimeStr != "--:--") {
    int sr_h = sunriseTimeStr.substring(0, 2).toInt();
    int sr_m = sunriseTimeStr.substring(3, 5).toInt();
    int ss_h = sunsetTimeStr.substring(0, 2).toInt();
    int ss_m = sunsetTimeStr.substring(3, 5).toInt();
    
    int total_sr = sr_h * 60 + sr_m;
    int total_ss = ss_h * 60 + ss_m;
    String luzStr = "";
    
    if (sun_progress >= 0.5) {
      int night_mins = (1440 - total_ss) + total_sr;
      luzStr = tr("Noche: ", "Night: ") + String(night_mins / 60) + "h " + String(night_mins % 60) + "m";
    } else {
      int diff = total_ss - total_sr;
      if (diff < 0) diff += 24 * 60;
      luzStr = tr("Luz solar: ", "Daylight: ") + String(diff / 60) + "h " + String(diff % 60) + "m";
    }
    
    spr.setTextColor(spr.color565(150, 200, 255));
    spr.drawString(luzStr, centerX, centerY + 65);
  }

  spr.pushSprite(0, 0);
}

// ─── ZODIAC SCREEN ────────────────────────────────────────────────────────
struct ZodiacSign {
  const char* name_es;
  const char* name_en;
  const char* symbol;
  const char* dateRange_es;
  const char* dateRange_en;
  int starCount;
  int8_t stars[15][2]; // x, y (pixels relative to constellation center, J2000 sky projection)
  int lineCount;
  int8_t lines[16][2]; // idx1, idx2
  int8_t mainStar;     // brightest / alpha star index
};

const ZodiacSign zodiacs[12] = {
  // 0: Capricornio (Algedi, Dabih -> ω Cap -> Deneb Algedi -> triángulo clásico)
  {"Capricornio", "Capricorn", "♑", "22 Dic - 19 Ene", "Dec 22 - Jan 19", 10,
    {{74,-51}, {69,-35}, {27,39}, {18,51}, {-40,19}, {-58,-1}, {-63,-21}, {-74,-25}, {-33,-20}, {-6,-18}},
    10, {{0,1}, {1,2}, {2,3}, {3,4}, {4,5}, {5,6}, {6,7}, {7,8}, {8,9}, {9,1}}, 7},
  // 1: Acuario (Sadalsuud, Sadalmelik, urna en "Y" y chorros hacia Skat)
  {"Acuario", "Aquarius", "♒", "20 Ene - 18 Feb", "Jan 20 - Feb 18", 13,
    {{74,9}, {69,7}, {29,-6}, {-5,-28}, {-21,-23}, {-24,-35}, {-28,-29}, {-35,-29}, {-16,2}, {-52,2}, {-74,-5}, {-54,35}, {-49,26}},
    12, {{0,1}, {1,2}, {2,3}, {3,4}, {4,6}, {5,6}, {6,7}, {3,8}, {8,9}, {9,10}, {9,12}, {12,11}}, 3},
  // 2: Piscis (Anillo occidental "Circlet", lazo en V en Alrescha y pez norte)
  {"Piscis", "Pisces", "♓", "19 Feb - 20 Mar", "Feb 19 - Mar 20", 14,
    {{74,45}, {65,53}, {52,51}, {53,37}, {64,34}, {36,32}, {-21,29}, {-56,37}, {-74,47}, {-59,24}, {-46,1}, {-29,-53}, {-36,-42}, {-31,-33}},
    15, {{0,1}, {1,2}, {2,3}, {3,4}, {4,0}, {2,5}, {5,6}, {6,7}, {7,8}, {8,9}, {9,10}, {10,13}, {13,11}, {11,12}, {12,13}}, 10},
  // 3: Aries (Arco curvo real: 41 Ari, Hamal, Sheratan, Mesarthim)
  {"Aries", "Aries", "♈", "21 Mar - 19 Abr", "Mar 21 - Apr 19", 4,
    {{-58,-36}, {28,-2}, {54,22}, {57,36}},
    3, {{0,1}, {1,2}, {2,3}}, 1},
  // 4: Tauro (V de las Híades + Aldebarán + dos cuernos Elnath y Tianguan)
  {"Tauro", "Taurus", "♉", "20 Abr - 20 May", "Apr 20 - May 20", 10,
    {{-61,-53}, {-74,-18}, {4,-9}, {11,-1}, {14,8}, {4,7}, {-4,4}, {36,23}, {74,36}, {33,53}},
    9, {{0,2}, {2,3}, {3,4}, {1,6}, {6,5}, {5,4}, {4,7}, {7,8}, {7,9}}, 6},
  // 5: Géminis (Cástor y Pólux unidos por hombros y cuerpos paralelos)
  {"Géminis", "Gemini", "♊", "21 May - 20 Jun", "May 21 - Jun 20", 13,
    {{-43,-46}, {-14,-37}, {9,-58}, {21,-9}, {47,5}, {57,5}, {-57,-25}, {-55,-5}, {-25,8}, {-5,16}, {28,39}, {19,58}, {-32,-24}},
    12, {{0,1}, {1,2}, {1,3}, {3,4}, {4,5}, {0,12}, {12,6}, {6,7}, {6,8}, {8,9}, {9,10}, {8,11}}, 6},
  // 6: Cáncer (Y invertida clásica: ι Cnc, Asellus Borealis/Australis, Acubens y Tarf)
  {"Cáncer", "Cancer", "♋", "21 Jun - 22 Jul", "Jun 21 - Jul 22", 5,
    {{-13,-58}, {-8,-15}, {-9,5}, {-30,42}, {30,58}},
    4, {{0,1}, {1,2}, {2,3}, {2,4}}, 4},
  // 7: Leo (La Hoz / cabeza con Régulo + cuerpo + triángulo trasero hasta Denébola)
  {"Leo", "Leo", "♌", "23 Jul - 22 Ago", "Jul 23 - Aug 22", 10,
    {{74,-18}, {59,-22}, {51,-32}, {26,-20}, {22,-4}, {36,10}, {35,32}, {-37,-7}, {-37,16}, {-74,20}},
    11, {{0,1}, {1,2}, {2,3}, {3,4}, {4,5}, {5,6}, {4,7}, {6,8}, {7,8}, {7,9}, {8,9}}, 6},
  // 8: Virgo (Rombo central con Porrima, Vindemiatrix y Spica + extremidades)
  {"Virgo", "Virgo", "♍", "23 Ago - 22 Sep", "Aug 23 - Sep 22", 11,
    {{74,-7}, {49,2}, {30,4}, {18,-12}, {12,-38}, {-15,2}, {-7,38}, {-39,-5}, {-51,20}, {-74,19}, {-48,35}},
    13, {{0,1}, {1,2}, {2,3}, {3,4}, {3,5}, {5,2}, {2,6}, {6,5}, {5,7}, {5,8}, {8,9}, {6,10}, {10,8}}, 6},
  // 9: Libra (Balanza clásica: Zubeneschamali, Zubenelgenubi, Zubenelhakrabi y platillos)
  {"Libra", "Libra", "♎", "23 Sep - 22 Oct", "Sep 23 - Oct 22", 6,
    {{-3,-58}, {32,-20}, {-28,-27}, {14,32}, {-30,48}, {-32,58}},
    6, {{0,1}, {0,2}, {1,2}, {1,3}, {2,4}, {4,5}}, 0},
  // 10: Escorpio (Pinzas triples, Antares y cola curva en J hasta Shaula/Lesath)
  {"Escorpio", "Scorpio", "♏", "23 Oct - 21 Nov", "Oct 23 - Nov 21", 14,
    {{49,-58}, {54,-44}, {56,-27}, {33,-29}, {25,-25}, {18,-16}, {3,14}, {-1,54}, {-20,58}, {-46,57}, {-56,43}, {-51,37}, {-42,28}, {-39,29}},
    13, {{0,1}, {1,2}, {1,3}, {3,4}, {4,5}, {5,6}, {6,7}, {7,8}, {8,9}, {9,10}, {10,11}, {11,12}, {12,13}}, 4},
  // 11: Sagitario (La clásica Tetera: pico, tapa, cuerpo y asa)
  {"Sagitario", "Sagittarius", "♐", "22 Nov - 21 Dic", "Nov 22 - Dec 21", 8,
    {{74,6}, {38,-1}, {30,50}, {20,-50}, {-22,-32}, {-45,-40}, {-74,-24}, {-62,0}},
    11, {{0,1}, {0,2}, {1,2}, {1,3}, {3,4}, {1,4}, {2,7}, {4,7}, {4,5}, {5,6}, {6,7}}, 2}
};

int getZodiacIndex(int month, int day) {
  if ((month == 12 && day >= 22) || (month == 1 && day <= 19)) return 0;
  if ((month == 1 && day >= 20) || (month == 2 && day <= 18)) return 1;
  if ((month == 2 && day >= 19) || (month == 3 && day <= 20)) return 2;
  if ((month == 3 && day >= 21) || (month == 4 && day <= 19)) return 3;
  if ((month == 4 && day >= 20) || (month == 5 && day <= 20)) return 4;
  if ((month == 5 && day >= 21) || (month == 6 && day <= 20)) return 5;
  if ((month == 6 && day >= 21) || (month == 7 && day <= 22)) return 6;
  if ((month == 7 && day >= 23) || (month == 8 && day <= 22)) return 7;
  if ((month == 8 && day >= 23) || (month == 9 && day <= 22)) return 8;
  if ((month == 9 && day >= 23) || (month == 10 && day <= 22)) return 9;
  if ((month == 10 && day >= 23) || (month == 11 && day <= 21)) return 10;
  return 11;
}

void drawZodiacUI(struct tm* timeinfo) {
  spr.fillSprite(TFT_BLACK);
  
  int month = timeinfo->tm_mon + 1;
  int day = timeinfo->tm_mday;
  int zIdx = getZodiacIndex(month, day);
  
  const ZodiacSign& z = zodiacs[zIdx];
  
  unsigned long now = millis();

  // Background stars with twinkling
  for (int i = 0; i < 30; i++) {
    int sx = (i * 137) % 240;
    int sy = (i * 93) % 240;
    float phase = (now * 0.003) + (i * 2.0);
    uint8_t b = 70 + 50 * sin(phase); // brightness between 20 and 120
    spr.drawPixel(sx, sy, spr.color565(b, b, b));
  }
  
  // Shooting stars
  static float ss_x = -100, ss_y = -100, ss_vx = 0, ss_vy = 0;
  static unsigned long last_ss_time = 0;
  static bool ss_active = false;

  if (!ss_active && (now - last_ss_time > 2000)) { // 2s cooldown
    if (random(100) < 3) { // chance to spawn
      ss_x = random(20, 220);
      ss_y = 0;
      ss_vx = random(4, 10) * (random(2) == 0 ? 1 : -1);
      ss_vy = random(4, 10);
      ss_active = true;
    }
  }

  if (ss_active) {
    ss_x += ss_vx;
    ss_y += ss_vy;
    spr.drawLine(ss_x, ss_y, ss_x - ss_vx * 1.5, ss_y - ss_vy * 1.5, TFT_WHITE);
    if (ss_x < -20 || ss_x > 260 || ss_y > 260) {
      ss_active = false;
      last_ss_time = now;
    }
  }
  
  // Drawing constellation
  int cx = centerX;
  int cy = centerY + 8; // centered cleanly between header (y=48) and bottom edge
  float scale = 1.0f;
  
  // Lines
  for (int i = 0; i < z.lineCount; i++) {
    int idx1 = z.lines[i][0];
    int idx2 = z.lines[i][1];
    int x1 = cx + (int)roundf(z.stars[idx1][0] * scale);
    int y1 = cy + (int)roundf(z.stars[idx1][1] * scale);
    int x2 = cx + (int)roundf(z.stars[idx2][0] * scale);
    int y2 = cy + (int)roundf(z.stars[idx2][1] * scale);
    spr.drawLine(x1, y1, x2, y2, spr.color565(75, 105, 185));
  }
  
  // Stars with subtle twinkling
  for (int i = 0; i < z.starCount; i++) {
    int x = cx + (int)roundf(z.stars[i][0] * scale);
    int y = cy + (int)roundf(z.stars[i][1] * scale);
    
    // twinkle effect based on time and star index
    float phase = (now * 0.002) + (i * 1.5);
    bool isMain = (i == z.mainStar);
    int r = (isMain ? 3 : 2) + (int)roundf(0.6f * sin(phase));
    
    if (isMain) {
      spr.drawCircle(x, y, r + 2, spr.color565(130, 110, 60));
      spr.drawLine(x - r - 3, y, x + r + 3, y, spr.color565(200, 190, 130));
      spr.drawLine(x, y - r - 3, x, y + r + 3, spr.color565(200, 190, 130));
      spr.fillCircle(x, y, r, spr.color565(255, 245, 200));
    } else {
      spr.fillCircle(x, y, r, spr.color565(210, 230, 255));
      spr.drawCircle(x, y, r + 1, spr.color565(90, 120, 200));
    }
  }
  
  // Text
  spr.setTextDatum(MC_DATUM);
  spr.setTextColor(TFT_WHITE, TFT_BLACK);
  
  // Name
  spr.setTextFont(2);
  spr.setTextSize(1);
  spr.drawString(tr(z.name_es, z.name_en), centerX, 20);
  
  // Date Range
  spr.setTextColor(spr.color565(150, 150, 150), TFT_BLACK);
  spr.drawString(tr(z.dateRange_es, z.dateRange_en), centerX, 40);
  
  // Symbol
  spr.setTextFont(4);
  spr.setTextSize(1);
  spr.setTextColor(spr.color565(255, 200, 100), TFT_BLACK);
  spr.drawString(String(z.symbol), centerX, 240 - 20);
}

// ─── ELECTRICITY SCREEN ───────────────────────────────────────────────────
void drawElectricityUI(struct tm* timeinfo) {
  spr.fillSprite(TFT_BLACK);
  
  spr.setTextDatum(MC_DATUM);
  spr.setTextColor(TFT_WHITE);
  spr.setTextFont(1);
  spr.setTextSize(2);
  spr.drawString(tr("PRECIO LUZ", "ELEC PRICE"), centerX, 25);
  if (!electricity_valid) {
    spr.setTextSize(1);
    spr.drawString(tr("Cargando...", "Loading..."), centerX, centerY);
    return;
  }
  
  int cur_h = timeinfo->tm_hour;
  float p_cur = electricity_prices[cur_h];
  float p_prev = (cur_h > 0) ? electricity_prices[cur_h - 1] : electricity_prices[0];
  float p_next = (cur_h < 23) ? electricity_prices[cur_h + 1] : electricity_prices[23];
  
  // Find min/max for scaling and coloring
  float p_min = 999.0;
  float p_max = -999.0;
  for (int i=0; i<24; i++) {
    if (electricity_prices[i] < p_min) p_min = electricity_prices[i];
    if (electricity_prices[i] > p_max) p_max = electricity_prices[i];
  }
  if (p_max == p_min) p_max = p_min + 0.01; // Avoid div by zero
  
  // Function to get color based on price
  auto getPriceColor = [&](float p) -> uint16_t {
    float norm = (p - p_min) / (p_max - p_min);
    if (norm < 0) norm = 0;
    if (norm > 1) norm = 1;
    uint8_t r, g, b = 0;
    if (norm < 0.5) {
      r = norm * 2.0 * 255.0;
      g = 255;
    } else {
      r = 255;
      g = (1.0 - norm) * 2.0 * 255.0;
    }
    return spr.color565(r, g, b);
  };
  
  // Draw current price
  spr.setTextColor(getPriceColor(p_cur));
  spr.setTextFont(4); // large font
  spr.setTextSize(1);
  char buf[30];
  sprintf(buf, "%.3f", p_cur);
  spr.drawString(String(buf), centerX, 70);

  // ── Icons flanking the price ──
  // ⚡ Lightning bolt — left of price (moved closer)
  {
    int bx = centerX - 68; // left edge of 10×18 bounding box
    int by = 61;            // vertically centered at y=70
    spr.fillTriangle(bx + 3, by,     bx + 10, by,     bx + 3, by + 10, TFT_YELLOW);
    spr.fillTriangle(bx,     by + 8, bx + 7,  by + 8, bx + 2, by + 18, TFT_YELLOW);
  }
  // € Euro sign — right of price (filled-circle C shape, gap on right)
  {
    int ex = centerX + 65;
    int ey = 70;
    spr.fillCircle(ex, ey, 9, TFT_WHITE);            // outer disk
    spr.fillCircle(ex, ey, 5, TFT_BLACK);             // inner hole → ring
    spr.fillRect(ex + 3, ey - 10, 8, 20, TFT_BLACK);  // cut right side open
    spr.fillRect(ex - 9, ey - 3,  10, 2, TFT_WHITE);  // upper bar
    spr.fillRect(ex - 9, ey + 1,  10, 2, TFT_WHITE);  // lower bar
  }
  
  spr.setTextFont(1);
  spr.setTextSize(1);
  spr.drawString("Euros/kWh", centerX, 95);
  
  // Draw Max/Min
  spr.setTextFont(1);
  spr.setTextSize(1);
  
  spr.setTextColor(TFT_RED);
  sprintf(buf, "Max: %.3f", p_max);
  spr.drawString(String(buf), centerX - 60, 120);
  
  spr.setTextColor(TFT_GREEN);
  sprintf(buf, "Min: %.3f", p_min);
  spr.drawString(String(buf), centerX + 60, 120);
  
  // Draw Graph
  int g_x = 10;
  int g_w = 220;
  int g_y = 225;
  int g_h = 75;
  
  float bar_w = (float)g_w / 24.0;
  for (int i=0; i<24; i++) {
    int display_h = (cur_h - 11 + i + 24) % 24;
    int bx = g_x + i * bar_w;

    // Skip hours that belong to the next day (i > 11 means right of center,
    // and if display_h < cur_h the modulo has wrapped around to tomorrow)
    bool is_next_day = (i > 11) && (display_h < cur_h);
    if (is_next_day) continue;

    float norm = (electricity_prices[display_h] - p_min) / (p_max - p_min);
    int bh = max(2.0f, norm * g_h);
    int by = g_y - bh;
    
    uint16_t b_color = getPriceColor(electricity_prices[display_h]);
    if (display_h == cur_h) {
      spr.fillRect(bx, by, bar_w - 1, bh, TFT_WHITE);
      spr.fillRect(bx + 1, by + 1, bar_w - 3, bh - 2, b_color);
      // Indicator line above
      spr.drawLine(bx + (bar_w/2), by - 2, bx + (bar_w/2), by - 6, TFT_WHITE);
      // Label current hour
      spr.setTextColor(TFT_WHITE);
      spr.setTextDatum(TC_DATUM);
      spr.drawString(String(display_h), bx + bar_w/2, g_y + 2);
    } else {
      spr.fillRect(bx, by, bar_w - 1, bh, b_color);
      // Draw sparse hours (e.g. every 6 hours) but don't overlap center
      if (display_h % 6 == 0 && abs(i - 11) > 2) { 
        spr.setTextColor(TFT_DARKGREY);
        spr.setTextDatum(TC_DATUM);
        spr.drawString(String(display_h), bx + bar_w/2, g_y + 2);
      }
    }
  }
}

// ─── ELECTRICITY CLOCK SCREEN ──────────────────────────────────────────────
void drawElecClockUI(struct tm* timeinfo) {
  spr.fillSprite(TFT_BLACK);

  if (!electricity_valid) {
    return;
  }

  // Find min/max for scaling and coloring
  float p_min = 999.0;
  float p_max = -999.0;
  for (int i=0; i<24; i++) {
    if (electricity_prices[i] < p_min) p_min = electricity_prices[i];
    if (electricity_prices[i] > p_max) p_max = electricity_prices[i];
  }
  if (p_max == p_min) p_max = p_min + 0.01;

  auto getPriceColor = [&](float p) -> uint16_t {
    float norm = (p - p_min) / (p_max - p_min);
    if (norm < 0) norm = 0;
    if (norm > 1) norm = 1;
    uint8_t r, g, b = 0;
    if (norm < 0.5) {
      r = norm * 2.0 * 255.0;
      g = 255;
    } else {
      r = 255;
      g = (1.0 - norm) * 2.0 * 255.0;
    }
    return spr.color565(r, g, b);
  };

  // Draw 24h Ring
  for (int h=0; h<24; h++) {
    int start_a = (h * 15 + 180) % 360;
    int end_a = start_a + 15;
    
    if (h == timeinfo->tm_hour) {
      // Highlight current hour ring segment
      if ((millis() / 1000) % 2 == 0) {
        spr.drawArc(centerX, centerY, 118, 93, start_a, end_a, getPriceColor(electricity_prices[h]), TFT_BLACK, false);
      }
      // If odd second, do nothing so it leaves a black gap (blinks)
    } else {
      spr.drawArc(centerX, centerY, 115, 96, start_a, end_a, getPriceColor(electricity_prices[h]), TFT_BLACK, false);
    }
  }

  // Draw ticks to separate hours
  for (int i=0; i<24; i++) {
    float a = i * 15 * DEG_TO_RAD - PI/2.0;
    int x1 = centerX + cos(a) * 96;
    int y1 = centerY + sin(a) * 96;
    int x2 = centerX + cos(a) * 115;
    int y2 = centerY + sin(a) * 115;
    spr.drawLine(x1, y1, x2, y2, TFT_BLACK);
  }

  // Draw Sunlight Inner Arc (slim arc right inside the 24h ring)
  if (sunriseTimeStr != "--:--" && sunsetTimeStr != "--:--") {
    float sunriseHour = sunriseTimeStr.substring(0, 2).toFloat() + sunriseTimeStr.substring(3, 5).toFloat() / 60.0;
    float sunsetHour = sunsetTimeStr.substring(0, 2).toFloat() + sunsetTimeStr.substring(3, 5).toFloat() / 60.0;
    int sun_start = ((int)(sunriseHour * 15) + 180) % 360;
    int sun_end = ((int)(sunsetHour * 15) + 180) % 360;
    
    if (sun_start > sun_end) {
      spr.drawArc(centerX, centerY, 93, 89, sun_start, 360, TFT_YELLOW, TFT_BLACK, false);
      spr.drawArc(centerX, centerY, 93, 89, 0, sun_end, TFT_YELLOW, TFT_BLACK, false);
    } else {
      spr.drawArc(centerX, centerY, 93, 89, sun_start, sun_end, TFT_YELLOW, TFT_BLACK, false);
    }
    
    // Dibujar un sol pequeño centrado sobre el arco de luz solar
    float mid_sun_angle = (sun_start + sun_end) / 2.0f;
    if (sun_start > sun_end) {
      mid_sun_angle = (sun_start + sun_end + 360.0f) / 2.0f;
      if (mid_sun_angle >= 360.0f) mid_sun_angle -= 360.0f;
    }
    float sun_rad = (mid_sun_angle + 90.0f) * M_PI / 180.0f;
    int sx = centerX + (int)roundf(cos(sun_rad) * 91.0f);
    int sy = centerY + (int)roundf(sin(sun_rad) * 91.0f);
    
    spr.fillCircle(sx, sy, 4, TFT_YELLOW);
    for (int i = 0; i < 8; i++) {
      float ra = (i * 45) * M_PI / 180.0f;
      spr.drawLine(sx + (int)roundf(cos(ra) * 5.0f), sy + (int)roundf(sin(ra) * 5.0f),
                   sx + (int)roundf(cos(ra) * 7.0f), sy + (int)roundf(sin(ra) * 7.0f), TFT_YELLOW);
    }
  }

  // Subtle tick dots for intermediate 3h marks (3, 9, 15, 21)
  for (int i = 3; i < 24; i += 6) {
    float a = i * 15 * DEG_TO_RAD - PI/2.0;
    int dx = centerX + (int)roundf(cos(a) * 82.0f);
    int dy = centerY + (int)roundf(sin(a) * 82.0f);
    spr.fillCircle(dx, dy, 1, spr.color565(120, 130, 145));
  }

  // Draw hour labels (0, 6, 12, 18) with generous separation from center price
  spr.setTextDatum(MC_DATUM);
  spr.setTextColor(spr.color565(220, 225, 235));
  spr.setTextFont(2);
  spr.setTextSize(1);
  for (int i=0; i<24; i+=6) {
    float a = i * 15 * DEG_TO_RAD - PI/2.0;
    int lx = centerX + (int)roundf(cos(a) * 78.0f);
    int ly = centerY + (int)roundf(sin(a) * 78.0f);
    spr.drawString(String(i), lx, ly);
  }

  // Info in center
  spr.setTextDatum(MC_DATUM);

  char buf[32];
  
  // Max (Top)
  spr.setTextSize(1);
  spr.setTextColor(spr.color565(255, 95, 95));
  spr.setTextFont(2);
  sprintf(buf, "Max: %.3f", p_max);
  spr.drawString(String(buf), centerX, centerY - 54);
  
  // Current Price (Center, centered cleanly between 18 and 6)
  spr.setTextFont(4); 
  spr.setTextSize(2); 
  spr.setTextColor(getPriceColor(electricity_prices[timeinfo->tm_hour]));
  sprintf(buf, "%.2f", electricity_prices[timeinfo->tm_hour]);
  spr.drawString(String(buf), centerX, centerY - 6);

  // Unit: crisp vector € + /kWh centered right below the price (no black erase box)
  {
    spr.setTextFont(2);
    spr.setTextSize(1);
    const char* unitTxt = "/kWh";
    int uw = spr.textWidth(unitTxt);
    int euroW = 13;
    int gap = 3;
    int totalW = euroW + gap + uw;
    int ux = centerX - totalW / 2;
    int ey = centerY + 30;
    int ex = ux + 6;

    // Anti-aliased C-arc open on the right (230°..310° gap at 3 o'clock)
    spr.drawArc(ex, ey, 6, 4, 310, 360, TFT_WHITE, TFT_BLACK, false);
    spr.drawArc(ex, ey, 6, 4, 0, 230, TFT_WHITE, TFT_BLACK, false);
    spr.drawFastHLine(ex - 7, ey - 2, 9, TFT_WHITE);
    spr.drawFastHLine(ex - 7, ey + 1, 9, TFT_WHITE);

    spr.setTextDatum(ML_DATUM);
    spr.setTextColor(spr.color565(185, 195, 210));
    spr.drawString(unitTxt, ux + euroW + gap, ey + 1);
    spr.setTextDatum(MC_DATUM);
  }

  // Min (Bottom)
  spr.setTextSize(1);
  spr.setTextColor(spr.color565(80, 235, 130));
  spr.setTextFont(2);
  sprintf(buf, "Min: %.3f", p_min);
  spr.drawString(String(buf), centerX, centerY + 53);

  // ⚡ Lightning bolt — moving hand inside the price ring
  {
    float current_hour = timeinfo->tm_hour + 0.5;
    float a = current_hour * 15.0 * DEG_TO_RAD - PI/2.0;
    int r_bolt = 105; // Centered inside the 96..115 ring
    int bx = centerX + (int)roundf(cos(a) * r_bolt) - 5; 
    int by = centerY + (int)roundf(sin(a) * r_bolt) - 9; 
    uint16_t cur_color = getPriceColor(electricity_prices[timeinfo->tm_hour]);
    uint16_t inv_color = ~cur_color; // Contrasting color
    spr.fillTriangle(bx + 3, by,     bx + 10, by,     bx + 3, by + 10, inv_color);
    spr.fillTriangle(bx,     by + 8, bx + 7,  by + 8, bx + 2, by + 18, inv_color);
  }
}

// Returns AQI color matching AQICN standard palette
static uint16_t getAqiColor(int aqi) {
  if (aqi <= 50)  return spr.color565(0,   215, 120); // Vibrant Emerald Green
  if (aqi <= 100) return spr.color565(255, 220,  40); // Bright Yellow
  if (aqi <= 150) return spr.color565(255, 140,  30); // Warm Orange
  if (aqi <= 200) return spr.color565(235,  40,  50); // Coral Red
  if (aqi <= 300) return spr.color565(165,  45, 225); // Violet Purple
  return spr.color565(160,  35,  55);                 // Deep Maroon
}

static String getAqiLabel(int aqi) {
  if (aqi <= 50)  return tr("BUENO", "GOOD");
  if (aqi <= 100) return tr("MODERADO", "MODERATE");
  if (aqi <= 150) return tr("SENSIBLE", "SENSITIVE");
  if (aqi <= 200) return tr("INSALUBRE", "UNHEALTHY");
  if (aqi <= 300) return tr("MUY MALO", "VERY POOR");
  return tr("PELIGROSO", "HAZARDOUS");
}

void drawAirQualityUI() {
  spr.fillSprite(TFT_BLACK);
  spr.setTextDatum(MC_DATUM);

  if (!currentAQI.valid) {
    spr.fillCircle(centerX, centerY, radarRadius - 2, spr.color565(12, 16, 24));
    spr.drawCircle(centerX, centerY, radarRadius - 2, spr.color565(40, 55, 75));
    spr.setTextColor(spr.color565(180, 205, 235));
    spr.setTextFont(2);
    spr.drawString(tr("Calidad del Aire", "Air Quality"), centerX, centerY - 15);
    spr.setTextColor(spr.color565(130, 150, 175));
    spr.setTextFont(1);
    spr.drawString(tr("Obteniendo datos...", "Fetching data..."), centerX, centerY + 12);
    return;
  }

  int aqi = currentAQI.aqi;
  uint16_t aqiColor = getAqiColor(aqi);
  uint16_t bgColor  = spr.color565(8, 12, 18);

  // Clean dark circular background
  spr.fillCircle(centerX, centerY, radarRadius - 2, bgColor);

  // ── 1. Gauge Arc Tracks (Left & Right Symmetric) ──────────────────────────
  // TFT_eSPI drawArc starts at 6 o'clock (0°/360°) and sweeps clockwise:
  //   Angle 0°   = 6 o'clock (bottom)
  //   Angle 90°  = 9 o'clock (left)
  //   Angle 180° = 12 o'clock (top)
  //   Angle 270° = 3 o'clock (right)
  // Top gap (145° to 215°, 70° span) accommodates header clear of bezel.
  // Bottom gap (335° to 25°, 50° span) accommodates station name clear of bezel.
  // Left track:  25° -> 145° (120° span, sweeps upward along left)
  // Right track: 215° -> 335° (120° span, fills from 335° upward along right)
  int arcR_out = 114;
  int arcR_in  = 108;
  uint16_t trackColor = spr.color565(25, 36, 50);

  // Background arc tracks
  spr.drawArc(centerX, centerY, arcR_out, arcR_in, 25, 145, trackColor, bgColor, false);
  spr.drawArc(centerX, centerY, arcR_out, arcR_in, 215, 335, trackColor, bgColor, false);

  // Progress fill (0-300 AQI -> 0-120°)
  int arcAqi = aqi > 300 ? 300 : aqi;
  int arcDeg = (int)((arcAqi / 300.0f) * 120);

  if (arcDeg > 0) {
    // Left side grows from bottom (25°) upwards
    spr.drawArc(centerX, centerY, arcR_out, arcR_in, 25, 25 + arcDeg, aqiColor, bgColor, false);
    // Right side grows from bottom (335°) upwards
    spr.drawArc(centerX, centerY, arcR_out, arcR_in, 335 - arcDeg, 335, aqiColor, bgColor, false);
  }

  // ── 2. Top Title (Safe margin below round bezel) ─────────────────────────
  spr.setTextDatum(MC_DATUM);
  spr.setTextFont(2);
  spr.setTextColor(spr.color565(190, 215, 245));
  spr.drawString(tr("CALIDAD DEL AIRE", "AIR QUALITY"), centerX, 30);

  // ── 3. Central Big AQI Number & Category Badge ────────────────────────────
  spr.setTextFont(4);
  spr.setTextSize(2); // Crisp 52px numeric font, perfectly proportioned
  spr.setTextColor(aqiColor);
  spr.drawString(String(aqi), centerX, 88);

  // Category Badge (e.g. BUENO, MODERADO)
  spr.setTextFont(2);
  spr.setTextSize(1);
  String aqiLabel = getAqiLabel(aqi);
  int badgeW = spr.textWidth(aqiLabel) + 16;
  int badgeH = 17;
  int badgeY = 117;
  spr.fillRoundRect(centerX - badgeW / 2, badgeY, badgeW, badgeH, 4, spr.color565(14, 22, 32));
  spr.drawRoundRect(centerX - badgeW / 2, badgeY, badgeW, badgeH, 4, aqiColor);
  spr.setTextColor(aqiColor);
  spr.drawString(aqiLabel, centerX, badgeY + badgeH / 2);

  // ── 4. The 4 Pollutant Cards (PM2.5, PM10, O3, NO2) ───────────────────────
  auto drawPollutantCard = [](int cardCx, int cardCy, const char* name, float val, uint16_t nameCol) {
    int w = 42, h = 29;
    int x = cardCx - w / 2;
    int y = cardCy - h / 2;
    spr.fillRoundRect(x, y, w, h, 4, spr.color565(14, 20, 30));
    spr.drawRoundRect(x, y, w, h, 4, spr.color565(35, 50, 72));
    
    // Label
    spr.setTextDatum(MC_DATUM);
    spr.setTextFont(1);
    spr.setTextColor(nameCol);
    spr.drawString(name, cardCx, y + 8);

    // Value
    spr.setTextFont(2);
    spr.setTextColor(val >= 0 ? TFT_WHITE : spr.color565(120, 130, 145));
    if (val >= 0) {
      spr.drawString(String((int)round(val)), cardCx, y + 20);
    } else {
      spr.drawString("--", cardCx, y + 20);
    }
  };

  // Left column x=50, Right column x=190 (17px margin from central AQI number)
  // Top row y=78, Bottom row y=126
  drawPollutantCard(50,  78, "PM2.5", currentAQI.pm25, spr.color565(160, 205, 255));
  drawPollutantCard(190, 78, "PM10",  currentAQI.pm10, spr.color565(160, 205, 255));
  drawPollutantCard(50, 126, "O3",    currentAQI.o3,   spr.color565(160, 240, 190));
  drawPollutantCard(190, 126, "NO2",   currentAQI.no2,  spr.color565(255, 215, 160));

  // ── 5. Station Name at Bottom (Clean ASCII & title-cased) ──────────────────
  String cleanStation = "";
  bool capitalizeNext = true;
  for (unsigned int i = 0; i < currentAQI.stationName.length(); i++) {
    char c = currentAQI.stationName[i];
    // Map common accents to ASCII
    if ((unsigned char)c == 0xC3 && i + 1 < currentAQI.stationName.length()) {
      unsigned char nextC = (unsigned char)currentAQI.stationName[++i];
      if (nextC == 0xA1) c = 'a';
      else if (nextC == 0xA9) c = 'e';
      else if (nextC == 0xAD) c = 'i';
      else if (nextC == 0xB3) c = 'o';
      else if (nextC == 0xBA) c = 'u';
      else if (nextC == 0xB1) c = 'n';
      else continue;
    }
    if (isspace(c) || c == ',' || c == '-') {
      capitalizeNext = true;
      cleanStation += c;
    } else if (capitalizeNext) {
      cleanStation += (char)toupper(c);
      capitalizeNext = false;
    } else {
      cleanStation += (char)tolower(c);
    }
  }

  spr.setTextDatum(MC_DATUM);
  spr.setTextFont(2);
  spr.setTextColor(spr.color565(140, 185, 240));

  int splitIdx = -1;
  if (cleanStation.length() > 15) {
    splitIdx = cleanStation.indexOf(',', 6);
    if (splitIdx < 0 || splitIdx > 18) {
      splitIdx = cleanStation.indexOf(' ', cleanStation.length() / 2 - 2);
    }
  }

  if (splitIdx > 0 && splitIdx < (int)cleanStation.length() - 1) {
    String line1 = cleanStation.substring(0, splitIdx);
    String line2 = cleanStation.substring(splitIdx + 1);
    line1.trim();
    line2.trim();
    spr.drawString(line1, centerX, 178);
    spr.drawString(line2, centerX, 194);
  } else {
    spr.drawString(cleanStation, centerX, 186);
  }
}

// ─── CASIO F-91W SCREEN ────────────────────────────────────────────────────
// Draws one 7-segment digit/letter. Bits: a=1 b=2 c=4 d=8 e=16 f=32 g=64
static void casioDrawSegs(int x, int y, int w, int h, int t, uint8_t segs, uint16_t color) {
  int hh = (h - 3 * t) / 2;
  if (segs & 0x01) spr.fillRect(x + t + 1, y, w - 2 * t - 2, t, color);                 // a
  if (segs & 0x02) spr.fillRect(x + w - t, y + t + 1, t, hh - 2, color);                // b
  if (segs & 0x04) spr.fillRect(x + w - t, y + 2 * t + hh + 1, t, hh - 2, color);       // c
  if (segs & 0x08) spr.fillRect(x + t + 1, y + h - t, w - 2 * t - 2, t, color);         // d
  if (segs & 0x10) spr.fillRect(x, y + 2 * t + hh + 1, t, hh - 2, color);               // e
  if (segs & 0x20) spr.fillRect(x, y + t + 1, t, hh - 2, color);                        // f
  if (segs & 0x40) spr.fillRect(x + t + 1, y + t + hh, w - 2 * t - 2, t, color);        // g
}

static void casioDrawDigit(int x, int y, int w, int h, int t, int digit, uint16_t color) {
  static const uint8_t digitSegs[10] = {63, 6, 91, 79, 102, 109, 125, 7, 127, 111};
  if (digit < 0 || digit > 9) return;
  casioDrawSegs(x, y, w, h, t, digitSegs[digit], color);
}

void drawCasioUI(struct tm* timeinfo) {
  // Weekday letters as 7-segment patterns (SU MO TU WE TH FR SA)
  static const uint8_t dayL1[7] = {109, 55, 120, 62, 120, 113, 109};
  static const uint8_t dayL2[7] = {62, 63, 62, 121, 118, 80, 119};

  int hour24 = timeinfo->tm_hour;
  int minute = timeinfo->tm_min;
  int second = timeinfo->tm_sec;
  int wday   = constrain(timeinfo->tm_wday, 0, 6);
  int mday   = timeinfo->tm_mday;
  bool isPM  = hour24 >= 12;
  int hour12 = hour24 % 12;
  if (hour12 == 0) hour12 = 12;

  uint16_t white = spr.color565(235, 235, 235);
  uint16_t red   = spr.color565(215, 25, 25);
  uint16_t blue  = spr.color565(25, 75, 165);
  uint16_t lcd   = spr.color565(178, 190, 172);
  uint16_t ink   = spr.color565(25, 25, 25);
  uint16_t plate = spr.color565(20, 20, 20);

  spr.fillSprite(TFT_BLACK);
  spr.setTextSize(1);

  // ── Header: CASIO  F-91W ──
  spr.setTextColor(white, TFT_BLACK);
  spr.setTextFont(4);
  spr.setTextDatum(MC_DATUM);
  spr.drawString("CASIO", 100, 32);
  spr.setTextFont(2);
  spr.setTextDatum(ML_DATUM);
  spr.drawString("F-91W", 146, 34);

  // ── ALARM CHRONOGRAPH + LIGHT ──
  spr.setTextFont(1);
  spr.setTextDatum(MC_DATUM);
  spr.drawString("ALARM CHRONOGRAPH", 120, 56);
  spr.fillTriangle(22, 56, 28, 53, 28, 59, red);
  spr.setTextDatum(ML_DATUM);
  spr.drawString("LIGHT", 32, 56);

  // ── Blue frame + LCD ──
  spr.fillRoundRect(26, 66, 188, 114, 8, blue);
  spr.fillRoundRect(32, 72, 176, 102, 4, lcd);

  // Top row: PM, alarm bell, SU, 30
  spr.setTextFont(1);
  spr.setTextColor(ink, lcd);
  spr.setTextDatum(ML_DATUM);
  if (isPM) {
    spr.drawString("PM", 40, 86);
    spr.drawString("PM", 41, 86);
  }

  // Bell icon
  spr.fillTriangle(70, 80, 65, 90, 75, 90, ink);
  spr.fillRect(64, 90, 12, 2, ink);
  spr.fillRect(69, 93, 3, 2, ink);

  // Weekday (two letters)
  casioDrawSegs(86, 78, 16, 26, 4, dayL1[wday], ink);
  casioDrawSegs(108, 78, 16, 26, 4, dayL2[wday], ink);
  // Day of month (leading zero blanked)
  if (mday >= 10) casioDrawDigit(150, 78, 16, 26, 4, mday / 10, ink);
  casioDrawDigit(172, 78, 16, 26, 4, mday % 10, ink);

  // Main time HH:MM (12-hour, leading zero blanked)
  if (hour12 >= 10) casioDrawDigit(40, 110, 24, 54, 6, hour12 / 10, ink);
  casioDrawDigit(68, 110, 24, 54, 6, hour12 % 10, ink);
  if (second % 2 == 0) {              // blinking colon
    spr.fillRect(96, 125, 6, 6, ink);
    spr.fillRect(96, 143, 6, 6, ink);
  }
  casioDrawDigit(106, 110, 24, 54, 6, minute / 10, ink);
  casioDrawDigit(134, 110, 24, 54, 6, minute % 10, ink);

  // Seconds (smaller, aligned to the bottom)
  casioDrawDigit(164, 126, 16, 38, 4, second / 10, ink);
  casioDrawDigit(184, 126, 16, 38, 4, second % 10, ink);

  // ── MODE + ALARM ON-OFF/24HR ──
  spr.setTextFont(1);
  spr.setTextColor(white, TFT_BLACK);
  spr.fillTriangle(22, 190, 28, 187, 28, 193, red);
  spr.setTextDatum(ML_DATUM);
  spr.drawString("MODE", 32, 190);
  spr.setTextDatum(MC_DATUM);
  spr.drawString("ALARM ON-OFF/24HR", 120, 190);

  // ── WATER [WR] RESIST ──
  spr.setTextDatum(ML_DATUM);
  spr.drawString("WATER", 60, 210);
  spr.setTextDatum(MR_DATUM);
  spr.drawString("RESIST", 180, 210);

  spr.fillRoundRect(98, 200, 44, 20, 4, plate);
  spr.drawRoundRect(98, 200, 44, 20, 4, red);
  spr.setTextFont(2);
  spr.setTextColor(red, plate);
  spr.setTextDatum(MC_DATUM);
  spr.drawString("WR", 120, 210);
  spr.drawString("WR", 121, 210);   // faux bold
}

void drawCryptoUI() {
  spr.fillSprite(TFT_BLACK);
  
  if (crypto_prices_count == 0) {
    spr.setTextDatum(MC_DATUM);
    spr.setTextFont(2);
    spr.setTextColor(spr.color565(180, 205, 235));
    spr.drawString(pref_crypto_coin + " (" + pref_crypto_period + ")", centerX, 30);
    spr.setTextFont(1);
    spr.setTextColor(spr.color565(120, 140, 160));
    spr.drawString(tr("Cargando precios...", "Loading prices..."), centerX, centerY);
    return;
  }
  
  // Find min and max
  float minP = crypto_prices[0];
  float maxP = crypto_prices[0];
  for (int i = 1; i < crypto_prices_count; i++) {
    if (crypto_prices[i] < minP) minP = crypto_prices[i];
    if (crypto_prices[i] > maxP) maxP = crypto_prices[i];
  }
  
  if (maxP == minP) {
    maxP += 1.0f;
    minP -= 1.0f;
  }
  
  // ── 1. Top Title (Safe margin below round bezel) ──────────────────────────
  spr.setTextDatum(MC_DATUM);
  spr.setTextFont(2);
  spr.setTextColor(spr.color565(170, 200, 235));
  String periodStr = pref_crypto_period;
  periodStr.toUpperCase();
  spr.drawString(pref_crypto_coin + "  *  " + periodStr, centerX, 26);
  
  // ── 2. Current Price (Properly proportioned font, zero bezel clipping) ─────
  spr.setTextDatum(MC_DATUM);
  spr.setTextFont(4);
  // If price string is long (e.g. many decimals), fall back to font 2 to guarantee safety
  if (spr.textWidth(crypto_current_price) > 150) {
    spr.setTextFont(2);
  }
  spr.setTextColor(TFT_WHITE);
  spr.drawString(crypto_current_price, centerX, 48);
  
  // ── 3. Chart Dimensions & Background Panel ────────────────────────────────
  int chartX = 32;
  int chartY = 66;
  int chartW = 176;
  int chartH = 76;
  
  // Subtle rounded panel with border
  spr.fillRoundRect(chartX - 2, chartY - 2, chartW + 4, chartH + 4, 4, spr.color565(10, 15, 22));
  spr.drawRoundRect(chartX - 2, chartY - 2, chartW + 4, chartH + 4, 4, spr.color565(32, 45, 62));
  
  // Subtle horizontal grid guides at 25%, 50%, 75%
  for (int gy = 1; gy <= 3; gy++) {
    int yGrid = chartY + (chartH * gy) / 4;
    for (int gx = chartX + 4; gx < chartX + chartW - 4; gx += 8) {
      spr.drawPixel(gx, yGrid, spr.color565(22, 30, 42));
    }
  }
  
  // ── 4. BTC Benchmark Line (Dotted Orange) ─────────────────────────────────
  if (crypto_btc_prices_count > 1) {
    float btcMinP = crypto_btc_prices[0];
    float btcMaxP = crypto_btc_prices[0];
    for (int i = 1; i < crypto_btc_prices_count; i++) {
      if (crypto_btc_prices[i] < btcMinP) btcMinP = crypto_btc_prices[i];
      if (crypto_btc_prices[i] > btcMaxP) btcMaxP = crypto_btc_prices[i];
    }
    if (btcMaxP == btcMinP) { btcMaxP += 1.0f; btcMinP -= 1.0f; }
    
    int prevBtcX = -1;
    int prevBtcY = -1;
    uint16_t btcColor = spr.color565(255, 160, 20); // Warm Orange
    
    for (int i = 0; i < crypto_btc_prices_count; i++) {
      int x = chartX + (i * chartW) / (crypto_btc_prices_count - 1 > 0 ? crypto_btc_prices_count - 1 : 1);
      int y = chartY + chartH - ((crypto_btc_prices[i] - btcMinP) / (btcMaxP - btcMinP) * (chartH - 4)) - 2;
      y = constrain(y, chartY + 1, chartY + chartH - 1);
      
      if (prevBtcX != -1) {
        float dist = sqrt(pow(x - prevBtcX, 2) + pow(y - prevBtcY, 2));
        int steps = max(1, (int)(dist / 3));
        for (int j = 0; j <= steps; j++) {
          if (j % 2 == 0) {
            int px = prevBtcX + (x - prevBtcX) * j / steps;
            int py = prevBtcY + (y - prevBtcY) * j / steps;
            spr.drawPixel(px, py, btcColor);
            spr.drawPixel(px, py + 1, btcColor);
          }
        }
      }
      prevBtcX = x;
      prevBtcY = y;
    }
  }

  // ── 5. Selected Coin Line (Solid Green / Red with Glow) ────────────────────
  int prevX = -1;
  int prevY = -1;
  uint16_t coinColor = crypto_change_pct.startsWith("+") ? spr.color565(0, 230, 110) : (crypto_change_pct.startsWith("-") ? spr.color565(255, 60, 70) : TFT_WHITE);
  
  for (int i = 0; i < crypto_prices_count; i++) {
    int x = chartX + (i * chartW) / (crypto_prices_count - 1 > 0 ? crypto_prices_count - 1 : 1);
    int y = chartY + chartH - ((crypto_prices[i] - minP) / (maxP - minP) * (chartH - 6)) - 3;
    y = constrain(y, chartY + 1, chartY + chartH - 1);
    
    if (prevX != -1) {
      spr.drawLine(prevX, prevY, x, y, coinColor);
      spr.drawLine(prevX, prevY + 1, x, y + 1, coinColor);
    }
    prevX = x;
    prevY = y;
  }
  
  // ── 6. Percentage Change Badge ────────────────────────────────────────────
  spr.setTextDatum(MC_DATUM);
  spr.setTextFont(2);
  
  int badgeW = spr.textWidth(crypto_change_pct) + 16;
  int badgeH = 18;
  int badgeY = 158;
  
  uint16_t badgeBg, badgeBorder, badgeText;
  if (crypto_change_pct.startsWith("+")) {
    badgeBg = spr.color565(10, 32, 18);
    badgeBorder = spr.color565(0, 180, 80);
    badgeText = spr.color565(40, 240, 110);
  } else if (crypto_change_pct.startsWith("-")) {
    badgeBg = spr.color565(32, 12, 14);
    badgeBorder = spr.color565(200, 40, 50);
    badgeText = spr.color565(255, 80, 90);
  } else {
    badgeBg = spr.color565(18, 24, 32);
    badgeBorder = spr.color565(60, 80, 105);
    badgeText = TFT_WHITE;
  }
  
  spr.fillRoundRect(centerX - badgeW / 2, badgeY - badgeH / 2, badgeW, badgeH, 4, badgeBg);
  spr.drawRoundRect(centerX - badgeW / 2, badgeY - badgeH / 2, badgeW, badgeH, 4, badgeBorder);
  spr.setTextColor(badgeText);
  spr.drawString(crypto_change_pct, centerX, badgeY);
  
  // ── 7. Min and Max Stats Row (Clear of bottom bezel) ───────────────────────
  auto fmtP = [](float p) -> String {
    if (p >= 1000.0f) return String((int)round(p));
    if (p >= 1.0f) return String(p, 2);
    if (p >= 0.01f) return String(p, 4);
    return String(p, 5);
  };
  
  spr.setTextFont(1);
  spr.setTextColor(spr.color565(140, 165, 195));
  String minStr = "Min " + fmtP(minP);
  String maxStr = "Max " + fmtP(maxP);
  
  spr.setTextDatum(MR_DATUM);
  spr.drawString(minStr, centerX - 10, 182);
  
  spr.setTextDatum(ML_DATUM);
  spr.drawString(maxStr, centerX + 10, 182);
}
