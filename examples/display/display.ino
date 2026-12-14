/*
 Name:		display.ino
 Created:	10/20/2026 7:39:39 AM
 Description: Scheduling get data and Display change between Current, hourly, Daily and clock.
 Author:	Davy P.
*/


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

WiFiClientSecure secureClient;

open_meteoapi weather;
OpenMeteoCurrentData currentData;
OpenMeteoHourlyData hourlyData[OpenMeteoAppConfig::HOURLY_GET_COUNT];
OpenMeteoDailyData dailyData[OpenMeteoAppConfig::DAILY_GET_COUNT];

uint32_t nextCurrentFetchAt = 0;
uint32_t nextHourlyFetchAt = 0;
uint32_t nextDailyFetchAt = 0;

bool hasCurrentWeatherData = false;
bool hasHourlyWeatherData = false;
bool hasDailyWeatherData = false;

const char* const DAYS_OF_THE_WEEK[7] = {
    "Su", "Mo", "Tu", "We", "Th", "Fr", "Sa"
};

/*Display change varialbes*/
enum class WeatherRequestMode {
    Daily,
    Hourly,
    Current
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

bool timePrinted = false;
static const uint32_t CLOCK_SCREEN_DURATION_MS = 10000;
static const uint32_t WEATHER_SCREEN_DURATION_MS = 10000;

constexpr uint32_t DAILY_SIMPLEPLOT_INTERVAL_MS = 60000UL;
uint32_t nextDailySimpleplotAt = 0;

// Show Clock and Weather data
bool showClockScreen() {
    if (!isTimeSynchronized()) {
        return false;
    }

    Serial.println();
    Serial.println("Showing clock display");

    if (!timePrinted) {
        MeteoPrint::printTime(DAYS_OF_THE_WEEK);
        timePrinted = true;
    }

    // Replace with physical clock-display code here.

    displayPhase = DisplayPhase::Clock;
    displayUntil = millis() + CLOCK_SCREEN_DURATION_MS;
    return true;
}
bool showWeatherScreen(WeatherRequestMode mode) {
    switch (mode) {
    case WeatherRequestMode::Current:
        if (!hasCurrentWeatherData) {
            return false;
        }

        Serial.println();
        Serial.println("Showing current weather display");
        // Replace with physical current-weather display code here.
        break;

    case WeatherRequestMode::Daily:
        if (!hasDailyWeatherData) {
            return false;
        }
        Serial.println();
        Serial.println("Showing daily weather display"); //replace with physical TFT daily weather display code here
        break;

    case WeatherRequestMode::Hourly:
        if (!hasHourlyWeatherData) {
            return false;
        }
        Serial.println();
        Serial.println("Showing hourly weather display"); //replace with physical TFT hourly weather display code here
        break;

    default:
        Serial.println();
        Serial.println("Invalid weather screen mode");
        return false;
    }

    displayedWeatherMode = mode;
    displayPhase = DisplayPhase::Weather;
    displayUntil = millis() + WEATHER_SCREEN_DURATION_MS;
    return true;
}

// Switch between displays
void updateDisplay() {
    if (static_cast<int32_t>(millis() - displayUntil) < 0) {
        return;
    }

    switch (displayPhase) {
    case DisplayPhase::Clock:
        if (showWeatherScreen(WeatherRequestMode::Current)) {
            break;
        }

        if (showWeatherScreen(WeatherRequestMode::Daily)) {
            break;
        }

        if (showWeatherScreen(WeatherRequestMode::Hourly)) {
            break;
        }

        showClockScreen();
        break;

    case DisplayPhase::Weather:
        switch (displayedWeatherMode) {
        case WeatherRequestMode::Current:
            if (showWeatherScreen(WeatherRequestMode::Daily)) {
                break;
            }

            if (showWeatherScreen(WeatherRequestMode::Hourly)) {
                break;
            }

            showClockScreen();
            break;

        case WeatherRequestMode::Daily:
            if (showWeatherScreen(WeatherRequestMode::Hourly)) {
                break;
            }

            showClockScreen();
            break;

        case WeatherRequestMode::Hourly:
            showClockScreen();
            break;

        default:
            showClockScreen();
            break;
        }
        break;

    default:
        showClockScreen();
        break;
    }
}

// handle and test connection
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

// Simple plot
void simplePlotDailyWeather() {

    if (!hasDailyWeatherData ||
        !isDue(nextDailySimpleplotAt)) {
        return;
    }

    nextDailySimpleplotAt = millis() + 60000UL;

    Serial.println();
    Serial.println("Daily weather data:");

    for (uint8_t i = 0; i < OpenMeteoAppConfig::DAILY_GET_COUNT; ++i) {
        const OpenMeteoDailyData& day = dailyData[i];

        Serial.print("Day ");
        Serial.println(i + 1);

        Serial.print("Date: ");
        Serial.println(day.date);

        Serial.print("Weather code: ");
        Serial.println(day.weatherCode);

        Serial.print("Temperature maximum: ");
        Serial.println(day.temperatureMax);

        Serial.print("Temperature minimum: ");
        Serial.println(day.temperatureMin);

        Serial.print("Rain sum: ");
        Serial.println(day.rainSum);

        Serial.print("Wind speed maximum: ");
        Serial.println(day.windSpeedMax);

        Serial.println();
    }

    // Add physical plot/display code here.
}
void updateDailySimplePlot() {
    if (!isDue(nextDailySimpleplotAt)) {
        return;
    }

    nextDailySimpleplotAt = millis() + DAILY_SIMPLEPLOT_INTERVAL_MS;
    simplePlotDailyWeather();
}

//configs weather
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

    updateTimeSync(
        OpenMeteoAppConfig::NTP_SERVER,
        OpenMeteoAppConfig::TZ_INFO,
        OpenMeteoAppConfig::TIME_SYNC_INTERVAL_MS);

    updateWeatherData(true, true, true);//when change, comment case WeatherRequestMode:: in showWeatherScreen too

    updateDisplay();
    //updateDailySimplePlot();
}