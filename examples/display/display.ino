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
#include <open_meteoapi_print.h>

//#define CUSTOMCONFIG;//To keep updates and custom configuration

#ifdef CUSTOMCONFIG
#include "open_meteoapi_custom_config.h"
#else
#include <open_meteoapi_config.h>
#endif // CUSTOMCONFIG



/*Wi-Fi*/
const char* WIFI_SSID = "YOUR_SSID";//YOUR_SSID
const char* WIFI_PASS = "YOUR_PASSWORD";//YOUR_PASSWORD
constexpr uint32_t WIFI_RETRY_MS = 10000;
uint32_t lastWifiAttempt = 0;
bool wasConnected = false;

uint32_t nextCurrentFetchAt = 0;
uint32_t nextHourlyFetchAt = 0;
uint32_t nextDailyFetchAt = 0;

WiFiClientSecure secureClient;
open_meteoapi weather;
OpenMeteoCurrentData currentData;
OpenMeteoHourlyData hourlyData[OpenMeteoAppConfig::HOURLY_PRINT_COUNT];
OpenMeteoDailyData dailyData[OpenMeteoAppConfig::DAILY_PRINT_COUNT];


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


WeatherRequestMode displayedWeatherMode = WeatherRequestMode::Daily;
DisplayPhase displayPhase = DisplayPhase::Clock;
uint32_t displayUntil = 0;

bool hasCurrentWeatherData = false;
bool hasHourlyWeatherData = false;
bool hasDailyWeatherData = false;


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
        return GetDailyWeather(weather, dailyData, OpenMeteoAppConfig::HOURLY_PRINT_COUNT);

    case WeatherRequestMode::Hourly:
        return GetHourlyWeather(weather, hourlyData, OpenMeteoAppConfig::DAILY_PRINT_COUNT);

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
            MeteoPrint::printCurrent(currentData);
        }
        else if (hasCurrentWeatherData) {
            Serial.println("Current weather fetch failed; using cached data.");
        }
        else {
            Serial.println("Current weather fetch failed; no cached data available.");
        }

        scheduleNextFetch(nextCurrentFetchAt, OpenMeteoAppConfig::CURRENT_FETCH_INTERVAL_MS, succeeded, OpenMeteoAppConfig::REQUEST_RETRY_INTERVAL_MS);
    }

    if (isDue(nextHourlyFetchAt)) {
        const bool succeeded =
            requestWeather(WeatherRequestMode::Hourly);

        if (succeeded) {
            hasHourlyWeatherData = true;
            MeteoPrint::printHourly(hourlyData, OpenMeteoAppConfig::HOURLY_PRINT_COUNT);
        }
        else if (hasHourlyWeatherData) {
            Serial.println("Hourly weather fetch failed; using cached data.");
        }
        else {
            Serial.println("Hourly weather fetch failed; no cached data available.");
        }

        scheduleNextFetch(nextHourlyFetchAt, OpenMeteoAppConfig::HOURLY_FETCH_INTERVAL_MS, succeeded, OpenMeteoAppConfig::REQUEST_RETRY_INTERVAL_MS);
    }

    if (isDue(nextDailyFetchAt)) {
        const bool succeeded = requestWeather(WeatherRequestMode::Daily);

        if (succeeded) {
            hasDailyWeatherData = true;
            MeteoPrint::printDaily(dailyData, OpenMeteoAppConfig::DAILY_PRINT_COUNT);
        }
        else if (hasDailyWeatherData) {
            Serial.println("Daily weather fetch failed; using cached data.");
        }
        else {
            Serial.println("Daily weather fetch failed; no cached data available.");
        }

        scheduleNextFetch(nextDailyFetchAt, OpenMeteoAppConfig::DAILY_FETCH_INTERVAL_MS, succeeded, OpenMeteoAppConfig::REQUEST_RETRY_INTERVAL_MS);
    }
}

// Show Clock and Weather data
bool showClockScreen() {
    Serial.println("Showing clock display");

    MeteoPrint::printTime(DAYS_OF_THE_WEEK);

    displayPhase = DisplayPhase::Clock;
    displayUntil = millis() + OpenMeteoAppConfig::CLOCK_SCREEN_DURATION_MS;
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
    displayUntil = millis() + OpenMeteoAppConfig::WEATHER_SCREEN_DURATION_MS;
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
    weather.setTimeout(OpenMeteoAppConfig::HTTP_TIMEOUT_MS);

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
    nextCurrentFetchAt = now;
    nextHourlyFetchAt = now + OpenMeteoAppConfig::INITIAL_HOURLY_DELAY_MS;
    nextDailyFetchAt = now + OpenMeteoAppConfig::INITIAL_DAILY_DELAY_MS;
}
void loop() {
    handleWiFi();
    updateTimeSync(OpenMeteoAppConfig::NTP_SERVER, OpenMeteoAppConfig::TZ_INFO, OpenMeteoAppConfig::TIME_SYNC_INTERVAL_MS);
    updateWeatherData();
    updateDisplay();
}
