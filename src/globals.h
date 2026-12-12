#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <TFT_eSPI.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include <vector>
#include <deque>

// --- VARIABLES GLOBALES Y DE CONFIGURACIÓN ---
extern const String FIRMWARE_VERSION;
extern SemaphoreHandle_t dataMutex;

extern String pref_ssid;
extern String pref_pass;
extern float pref_lat;
extern float pref_lon;
extern float pref_rad;
extern int pref_max_planes;
extern String pref_color;
extern bool pref_geoip;
extern String pref_airport_id;
extern String pref_lang;
extern String pref_units;
extern long pref_offset;
extern bool pref_dst;
extern String pref_tz;  // POSIX timezone string (e.g. "CET-1CEST,M3.5.0,M10.5.0/3")

// Helper: get current UTC offset in seconds from the system (handles DST automatically)
long getCurrentUtcOffset();

extern int pref_ghost_mins;
extern int pref_ghost_speed;
extern int pref_ghost_trail;
extern int pref_clock_mode;

String tr(const String& es, const String& en);

extern TFT_eSPI tft;
extern TFT_eSprite spr;

extern const int centerX;
extern const int centerY;
extern const int radarRadius;

extern unsigned long lastFetchTime;
extern unsigned long lastDrawTime;
extern unsigned long lastWeatherFetch;
extern String apiErrorMsg;
extern std::deque<String> errorLog;
void addErrorLog(String msg);
extern int zoomAnimState;
extern const unsigned long fetchInterval;
extern const unsigned long drawInterval;

extern unsigned long airportDisplayStartTime;
extern bool showingAirport;
extern unsigned long lastAirportShowTime;
extern bool airportShownInitially;

extern unsigned long ledGreenUntil;
extern unsigned long ledRedUntil;

enum DisplayState {
  STATE_RADAR,
  STATE_TIME,
  STATE_WEATHER,
  STATE_RAIN_RADAR,
  STATE_MOON,
  STATE_HORIZON,
  STATE_ISS,
  STATE_SUN,
  STATE_ZODIAC,
  STATE_ELECTRICITY,
  STATE_ELEC_CLOCK,
  STATE_AIR_QUALITY,
  STATE_CRYPTO,
  STATE_CASIO,
  STATE_MAX
};
extern DisplayState currentState;
extern String pref_country;
extern unsigned long stateStartTime;
extern int timeDisplayMode;

void nextState();

extern String pref_aemet_key;
extern String pref_idema;
extern String pref_n2yo_key;
extern String pref_os_user;
extern String pref_os_pass;

// ISS Pass Prediction
extern long    iss_next_pass_time;     // Unix timestamp UTC del próximo paso
extern int     iss_next_pass_max_el;   // Elevación máxima en grados
extern int     iss_next_pass_duration; // Duración en segundos
extern unsigned long lastIssPassFetch;

// Screen Toggles
extern bool pref_show_radar;
extern bool pref_show_time;
extern bool pref_show_weather;
extern bool pref_show_moon;
extern bool pref_show_horizon;
extern bool pref_show_iss;
extern bool pref_show_sun;
extern bool pref_show_zodiac;
extern bool pref_show_electricity;
extern bool pref_show_elec_clock;
extern bool pref_show_aqi;
extern bool pref_show_crypto;
extern bool pref_show_casio;
extern bool pref_show_rain_radar;
extern String pref_crypto_coin;
extern String pref_crypto_period;
extern int pref_screen_time_s;
extern int pref_radar_time_s;

// Electricity Prices
extern float electricity_prices[24];
extern unsigned long lastElectricityFetch;
extern bool electricity_valid;

// Crypto
extern float crypto_prices[100];
extern int crypto_prices_count;
extern unsigned long lastCryptoFetch;
extern String crypto_current_price;
extern String crypto_change_pct;
extern float crypto_btc_prices[100];
extern int crypto_btc_prices_count;

// Air Quality (AQICN / waqi.info)
struct AirQualityData {
  int aqi;
  float pm25;
  float pm10;
  float o3;
  float no2;
  String stationName;
  bool valid;
};
extern AirQualityData currentAQI;
extern unsigned long lastAqiFetch;
extern String pref_aqicn_token;
extern int aqiHistory[24];

// ISS Data
extern float iss_lat;
extern float iss_lon;
extern float iss_last_lat;
extern float iss_last_lon;
extern unsigned long lastIssFetch;

// Sun Data
extern String sunriseTimeStr;
extern String sunsetTimeStr;
extern String solarNoonTimeStr;
extern float sun_progress;
extern unsigned long lastSunFetch;

// 3-day forecast data
struct DayForecast {
  int   weather_code;
  float tamax;
  float tamin;
  float prec_sum;   // mm
  int   prec_prob;  // % (precipitation probability)
  int   valid;
};
extern DayForecast forecast[3];  // [0]=today, [1]=tomorrow, [2]=day3
extern unsigned long lastForecastFetch;

// Rain Radar (RainViewer)
extern String rainviewer_tile_path;   // e.g. /v2/radar/1234567890/256/{z}/{x}/{y}/2/1_1.png
extern unsigned long lastRainRadarFetch;
extern bool pref_show_rain_radar;

struct WeatherData {
  float ta;
  float hr;
  float prec;
  float vv;
  float dv;
  float tamax;
  float tamin;
  int weather_code;
  int is_day;
  float gust;     // km/h or kt
  float pressure; // hPa
  float vis;      // nm
  int cloud_cover;// %
  String ubi;
  bool valid;
};
extern WeatherData currentWeather;

struct Point2D {
  float x;
  float y;
};
extern unsigned long lastGhostSpawnTime;
extern bool ghostActive;
extern float ghostX;
extern float ghostY;
extern float ghostVx;
extern float ghostVy;
extern std::vector<Point2D> ghostTrail;
extern unsigned long ghostTrailEndTime;

struct Airplane {
  String callsign;
  float lat;
  float lon;
  float altitude;
  float heading;
  float velocity;
  float verticalRate = 0.0f; // m/s
  float distanceKm;
  float bearingDeg;
  int category;
  unsigned long landedTime = 0;
};

extern std::vector<Airplane> planes;

extern Preferences preferences;
extern WebServer server;
extern DNSServer dnsServer;
extern bool isAPMode;
