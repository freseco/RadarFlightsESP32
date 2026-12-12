#include "globals.h"

SemaphoreHandle_t dataMutex = NULL;
const String FIRMWARE_VERSION = "26100701";

String pref_ssid = "";
String pref_pass = "";
float pref_lat = 40.4722;
float pref_lon = -3.5609;
float pref_rad = 20.0;
int pref_max_planes = 15;
String pref_color = "orange"; 
bool pref_geoip = false;
String pref_airport_id = "MAD";
String pref_lang = "es";
String pref_units = "m";
long pref_offset = 7200; // default 2h (CEST)
bool pref_dst = false;
String pref_tz = "CET-1CEST,M3.5.0,M10.5.0/3"; // Spain/Madrid POSIX TZ

long getCurrentUtcOffset() {
  struct tm timeinfo;
  if (getLocalTime(&timeinfo, 10)) {
    // Offset (incl. DST) = local wall clock interpreted as UTC minus real UTC epoch
    time_t nowT = time(nullptr);
    struct tm gt;
    gmtime_r(&nowT, &gt);
    gt.tm_isdst = timeinfo.tm_isdst;
    return (long)(nowT - mktime(&gt));
  }
  return pref_offset; // Fallback
}
int pref_ghost_mins = 10;
int pref_ghost_speed = 150;
int pref_ghost_trail = 100;
int pref_clock_mode = 0; // 0=Cycle, 1=Digital, 2=Analog12h, 3=Analog24h

bool pref_show_radar = true;
bool pref_show_time = true;
bool pref_show_weather = true;
bool pref_show_moon = true;
bool pref_show_horizon = true;
bool pref_show_iss = true;
bool pref_show_sun = true;
bool pref_show_zodiac = true;
int pref_screen_time_s = 30;
int pref_radar_time_s = 30;

float iss_lat = 0.0;
float iss_lon = 0.0;
float iss_last_lat = 0;
float iss_last_lon = 0;
unsigned long lastIssFetch = 0;

String sunriseTimeStr = "--:--";
String sunsetTimeStr = "--:--";
String solarNoonTimeStr = "--:--";
float sun_progress = 0.0;
unsigned long lastSunFetch = 0;

String tr(const String& es, const String& en) {
  if (pref_lang == "en") return en;
  return es;
}

TFT_eSPI tft = TFT_eSPI();
TFT_eSprite spr = TFT_eSprite(&tft); 

const int centerX = 120;
const int centerY = 120;
const int radarRadius = 110;

unsigned long lastFetchTime = 0;
unsigned long lastDrawTime = 0;
unsigned long lastWeatherFetch = 0;
String apiErrorMsg = "";
std::deque<String> errorLog;
void addErrorLog(String msg) {
  struct tm timeinfo;
  char timeStr[20] = "";
  if (getLocalTime(&timeinfo, 10)) {
    sprintf(timeStr, "[%02d:%02d:%02d] ", timeinfo.tm_hour, timeinfo.tm_min, timeinfo.tm_sec);
  }
  errorLog.push_front(String(timeStr) + msg);
  if (errorLog.size() > 5) {
    errorLog.pop_back();
  }
}
int zoomAnimState = 0;
const unsigned long fetchInterval = 60000;  // 60s – respeta límite OpenSky anónimo
const unsigned long drawInterval = 1000;   

unsigned long airportDisplayStartTime = 0;
bool showingAirport = false;
unsigned long lastAirportShowTime = 0;
bool airportShownInitially = false;

unsigned long ledGreenUntil = 0;
unsigned long ledRedUntil = 0;

DisplayState currentState = STATE_RADAR;
String pref_country = "Spain";
unsigned long stateStartTime = 0;
int timeDisplayMode = 0;

String pref_aemet_key = "";
String pref_idema = "";
String pref_n2yo_key = "";
String pref_os_user = "";
String pref_os_pass = "";

long    iss_next_pass_time     = 0;
int     iss_next_pass_max_el   = 0;
int     iss_next_pass_duration = 0;
unsigned long lastIssPassFetch = 0;

WeatherData currentWeather;

unsigned long lastGhostSpawnTime = 0;
bool ghostActive = false;
float ghostX = 0;
float ghostY = 0;
float ghostVx = 0;
float ghostVy = 0;
std::vector<Point2D> ghostTrail;
unsigned long ghostTrailEndTime = 0;

std::vector<Airplane> planes;

Preferences preferences;
WebServer server(80);
DNSServer dnsServer;
bool isAPMode = false;

bool pref_show_electricity = true;
bool pref_show_elec_clock = true;
bool pref_show_aqi = true;
float electricity_prices[24] = {0};
unsigned long lastElectricityFetch = 0;
bool electricity_valid = false;

// Air Quality data
AirQualityData currentAQI = {0, 0.0f, 0.0f, 0.0f, 0.0f, "", false};
unsigned long lastAqiFetch = 0;
String pref_aqicn_token = "996e5fe6b7adda4ed8bb3a401f9ffd95b452d294";
int aqiHistory[24] = {0};

bool pref_show_crypto = true;
bool pref_show_casio = true;
String pref_crypto_coin = "BTCUSDT";
String pref_crypto_period = "1d";
float crypto_prices[100] = {0};
int crypto_prices_count = 0;
unsigned long lastCryptoFetch = 0;
String crypto_current_price = "";
String crypto_change_pct = "";
float crypto_btc_prices[100];
int crypto_btc_prices_count = 0;

// 3-day forecast
DayForecast forecast[3] = {};
unsigned long lastForecastFetch = 0;

// Rain Radar (RainViewer)
String rainviewer_tile_path = "";
unsigned long lastRainRadarFetch = 0;
bool pref_show_rain_radar = true;
