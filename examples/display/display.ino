/*
 Name:		display.ino
 Created:	10/20/2026 7:39:39 AM
 Description: Display change between Daily, hourly and clock.
 Author:	Davy P.
*/

// this example is scheduling getdata and uses a subroutine to switch between the diffrent data arrays

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <time.h>
#include <esp_sntp.h>
#include <JsonListener.h>
#include <JsonStreamingParser.h>
#include <open_meteoapi.h>
#include <open_meteoapi_get.h>

//#define CUSTOMCONFIG;//To keep updates and custom configuration

#ifdef CUSTOMCONFIG
#include "open_meteoapi_custom_config.h"
#else
#include <open_meteoapi_config.h>
#endif // CUSTOMCONFIG

#include "open_meteoapi_print.h"

/*Wi-Fi*/
const char* WIFI_SSID = "YOUR_SSID";//YOUR_SSID
const char* WIFI_PASS = "YOUR_PASSWORD";//YOUR_PASSWORD
constexpr uint32_t WIFI_RETRY_MS = 10000;

/*Time*/
const char* NTP_SERVER = "pool.ntp.org";
const char* TZ_INFO = "CET-1CEST,M3.5.0,M10.5.0/3"; // Europe/Berlin
constexpr uint32_t TIME_SYNC_INTERVAL_MS = 86400000UL; // 24 hours
uint32_t nextTimeSyncAt = 0;

/*Polling intervals*/
constexpr uint32_t INITIAL_HOURLY_DELAY_MS = 10000;//startup get data delay
constexpr uint32_t INITIAL_DAILY_DELAY_MS = 20000;//startup get data delay

constexpr uint32_t CURRENT_FETCH_INTERVAL_MS = 60000;// 3000;//60000 every 60 seconds
constexpr uint32_t HOURLY_FETCH_INTERVAL_MS = 900000;// 5000;//900000 every 15 minutes
constexpr uint32_t DAILY_FETCH_INTERVAL_MS = 3600000;// 7000;//3600000 every 60 minutes

constexpr uint32_t REQUEST_RETRY_INTERVAL_MS = 10000;
uint32_t nextCurrentFetchAt = 0;
uint32_t nextHourlyFetchAt = 0;
uint32_t nextDailyFetchAt = 0;

/*Request sizes*/
constexpr uint8_t HOURLY_PRINT_COUNT = 6;
constexpr uint8_t DAILY_PRINT_COUNT = 3;
constexpr uint16_t HTTP_TIMEOUT_MS = 15000;

WiFiClientSecure secureClient;
open_meteoapi weather;

OpenMeteoCurrentData currentData;
OpenMeteoHourlyData hourlyData[HOURLY_PRINT_COUNT];
OpenMeteoDailyData dailyData[DAILY_PRINT_COUNT];

uint32_t lastWifiAttempt = 0;
bool wasConnected = false;

const char* const DAYS_OF_THE_WEEK[7] = {
    "Su", "Mo", "Tu", "We", "Th", "Fr", "Sa"
};

/*Display change varialbes*/
enum class WeatherRequestMode {
    Daily,
    Hourly
};

enum class DisplayPhase {
    Clock,
    Weather
};
// Weather contains Daily and Hourly
// so displays Clock -> Daily -> Clock -> Hourly

constexpr uint32_t CLOCK_SCREEN_DURATION_MS = 10000;
constexpr uint32_t WEATHER_SCREEN_DURATION_MS = 10000;

WeatherRequestMode displayedWeatherMode = WeatherRequestMode::Daily;
DisplayPhase displayPhase = DisplayPhase::Clock;
uint32_t displayUntil = 0;

bool hasCurrentWeatherData = false;
bool hasHourlyWeatherData = false;
bool hasDailyWeatherData = false;


// Scheduling get data
bool isDue(uint32_t nextFetchAt) {
    if (nextFetchAt == 0) {
        return true;
    }

    return static_cast<int32_t>(millis() - nextFetchAt) >= 0;
}
void scheduleNextFetch(uint32_t& nextFetchAt, uint32_t fetchIntervalMs, bool requestSucceeded) {
    const uint32_t interval = requestSucceeded ? fetchIntervalMs : REQUEST_RETRY_INTERVAL_MS;
    nextFetchAt = millis() + interval;
}

// Reads the local time.
void updateTimeSync() {
    if (WiFi.status() != WL_CONNECTED || !isDue(nextTimeSyncAt)) {
        return;
    }

    Serial.println("Synchronizing time with NTP server...");
    configTzTime(TZ_INFO, NTP_SERVER);
    nextTimeSyncAt = millis() + TIME_SYNC_INTERVAL_MS;
}

// Update interval weatherdata and viewing mode
WeatherRequestMode getNextWeatherMode(WeatherRequestMode mode) {
    switch (mode) {
    case WeatherRequestMode::Daily:
        return WeatherRequestMode::Hourly;

    case WeatherRequestMode::Hourly:
    default:
        return WeatherRequestMode::Daily;
    }
}
bool requestWeather(WeatherRequestMode mode) {
    switch (mode) {
    case WeatherRequestMode::Daily:
        return GetDailyWeather(weather, dailyData, DAILY_PRINT_COUNT);

    case WeatherRequestMode::Hourly:
        return GetHourlyWeather(weather, hourlyData, HOURLY_PRINT_COUNT);

    default:
        Serial.println("Invalid weather request mode");
        return false;
    }
}
void updateWeatherData() {
    if (isDue(nextCurrentFetchAt)) {
        const bool succeeded = GetCurrentWeather(weather, currentData);

        if (succeeded) {
            hasCurrentWeatherData = true;
        }
        else if (hasCurrentWeatherData) {
            Serial.println("Current weather fetch failed; using cached data.");
        }
        else {
            Serial.println("Current weather fetch failed; no cached data available.");
        }

        scheduleNextFetch(
            nextCurrentFetchAt,
            CURRENT_FETCH_INTERVAL_MS,
            succeeded);
    }

    if (isDue(nextHourlyFetchAt)) {
        const bool succeeded =
            requestWeather(WeatherRequestMode::Hourly);

        if (succeeded) {
            hasHourlyWeatherData = true;
        }
        else if (hasHourlyWeatherData) {
            Serial.println("Hourly weather fetch failed; using cached data.");
        }
        else {
            Serial.println("Hourly weather fetch failed; no cached data available.");
        }

        scheduleNextFetch(
            nextHourlyFetchAt,
            HOURLY_FETCH_INTERVAL_MS,
            succeeded);
    }

    if (isDue(nextDailyFetchAt)) {
        const bool succeeded =
            requestWeather(WeatherRequestMode::Daily);

        if (succeeded) {
            hasDailyWeatherData = true;
        }
        else if (hasDailyWeatherData) {
            Serial.println("Daily weather fetch failed; using cached data.");
        }
        else {
            Serial.println("Daily weather fetch failed; no cached data available.");
        }

        scheduleNextFetch(
            nextDailyFetchAt,
            DAILY_FETCH_INTERVAL_MS,
            succeeded);
    }
}

// Show Clock and Weather data
bool showClockScreen() {
    Serial.println("Showing clock display");

    MeteoPrint::printTime(DAYS_OF_THE_WEEK);

    displayPhase = DisplayPhase::Clock;
    displayUntil = millis() + CLOCK_SCREEN_DURATION_MS;
    return true;
}
bool showWeatherScreen(WeatherRequestMode mode) {
    switch (mode) {
    case WeatherRequestMode::Daily:
        if (!hasDailyWeatherData) {
            return false;
        }

        Serial.println("Showing daily weather display");
        // TFTLayoutWeatherDailyIcon(dailyData);
        break;

    case WeatherRequestMode::Hourly:
        if (!hasHourlyWeatherData) {
            return false;
        }

        Serial.println("Showing hourly weather display");
        // TFTLayoutWeatherHourlyIcon(hourlyData, HOURLY_PRINT_COUNT);
        break;

    default:
        Serial.println("Invalid weather screen mode");
        return false;
    }

    displayedWeatherMode = mode;
    displayPhase = DisplayPhase::Weather;
    displayUntil = millis() + WEATHER_SCREEN_DURATION_MS;
    return true;
}
void updateDisplay() {
    if (static_cast<int32_t>(millis() - displayUntil) < 0) {
        return;
    }

    switch (displayPhase) {
    case DisplayPhase::Clock:
        if (!showWeatherScreen(WeatherRequestMode::Daily)) {
            showClockScreen();
        }
        break;

    case DisplayPhase::Weather:
        if (displayedWeatherMode == WeatherRequestMode::Daily) {
            if (!showWeatherScreen(WeatherRequestMode::Hourly)) {
                showClockScreen();
            }
        }
        else {
            showClockScreen();
        }
        break;

    default:
        showClockScreen();
        break;
    }
}

// handles, test and configs
void testOpenMeteoConnection() {
    WiFiClientSecure client;
    client.setInsecure();

    Serial.println("Testing api.open-meteo.com...");

    if (!client.connect("api.open-meteo.com", 443)) {
        Serial.println("HTTPS connection failed");
        return;
    }

    Serial.println("HTTPS connection succeeded");
    client.stop();
}
void handleWiFi() {
    const bool connected = WiFi.status() == WL_CONNECTED;

    if (connected != wasConnected) {
        wasConnected = connected;

        if (connected) {
            Serial.print("WiFi connected, IP: ");
            Serial.println(WiFi.localIP());
        }
        else {
            Serial.println("WiFi disconnected");
        }
    }

    if (!connected &&
        static_cast<uint32_t>(millis() - lastWifiAttempt) >= WIFI_RETRY_MS) {
        lastWifiAttempt = millis();
        Serial.println("Connecting to WiFi...");
        WiFi.begin(WIFI_SSID, WIFI_PASS);
    }
}
void StartWeather() {
    //weather.begin(secureClient);   // location, timezone from config
    //weather.setCACert(rootCA);

    // No CA certificate is loaded in this example. Use setCACert() for production.
    secureClient.setInsecure();
    weather.begin(secureClient);
    weather.setTimeout(HTTP_TIMEOUT_MS);

    //weather.interval = 15000;

    Serial.println("Weather service initialized");
}

void setup() {
    Serial.begin(115200);
    delay(100);

    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
    lastWifiAttempt = millis();

    Serial.print("Connecting");
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }

    testOpenMeteoConnection();

    StartWeather();

    const uint32_t now = millis();
    nextTimeSyncAt = now;
    nextCurrentFetchAt = now;
    nextHourlyFetchAt = now + INITIAL_HOURLY_DELAY_MS;
    nextDailyFetchAt = now + INITIAL_DAILY_DELAY_MS;
}
void loop() {
    handleWiFi();
    updateTimeSync();
    updateWeatherData();
    updateDisplay();
}
