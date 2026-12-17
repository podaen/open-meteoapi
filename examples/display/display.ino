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

//#define CUSTOMCONFIG//To keep updates and custom configuration
//#include "Cert_open-meteo.h"
#include <open_meteoapi.h>
#include <open_meteoapi_get.h>
#include <open_meteoapi_print.h>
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
OpenMeteoGet weatherGet(weather);
LocalDateTime localDateTime;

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
// Clock -> Current -> Clock -> Hourly -> Clock -> Daily -> Clock -> ...

WeatherRequestMode displayedWeatherMode = WeatherRequestMode::Daily;
WeatherRequestMode weatherModeAfterClock = WeatherRequestMode::Daily;
DisplayPhase displayPhase = DisplayPhase::Clock;
uint32_t displayUntil = 0;

bool timePrinted = false;
static const uint32_t CLOCK_SCREEN_DURATION_MS = 5000UL;
static const uint32_t WEATHER_SCREEN_DURATION_MS = 5000UL;

// Show Clock and Weather data
bool showClockScreen() {
    if (!localDateTime.isTimeSynchronized()) {
        return false;
    }

    Serial.println();
    Serial.println("Showing clock display");

    //if (!timePrinted) {
    MeteoPrint::printTime(Serial, OpenMeteoAppConfig::DAYS_OF_THE_WEEK, OpenMeteoAppConfig::MONTHS);
    timePrinted = true;
    //}

    // Replace with physical clock-display code here.

    displayPhase = DisplayPhase::Clock;
    displayUntil = millis() + CLOCK_SCREEN_DURATION_MS;
    return true;
}
bool showWeatherScreen(WeatherRequestMode mode) {
    switch (mode) {
    case WeatherRequestMode::Current: {
        if (!weatherGet.hasCurrentWeatherData()) {
            return false;
        }
        const OpenMeteoCurrentData current = weatherGet.currentData();
        Serial.println();
        Serial.println("Showing current weather display");// Replace with physical weather display code here.
        MeteoPrint::printCurrent(Serial, current);
        break;
    }

    case WeatherRequestMode::Daily: {
        if (!weatherGet.hasDailyWeatherData()) {
            return false;
        }
        const OpenMeteoDailyData* daily = weatherGet.dailyData();
        Serial.println();
        Serial.println("Showing daily weather display");// Replace with physical weather display code here.
        MeteoPrint::printDaily(
            Serial,
            daily,
            OpenMeteoAppConfig::DAILY_DISPLAY_COUNT);
        break;
    }

    case WeatherRequestMode::Hourly: {
        if (!weatherGet.hasHourlyWeatherData()) {
            return false;
        }
        const OpenMeteoHourlyData* hourly = weatherGet.hourlyData();
        Serial.println();
        Serial.println("Showing hourly weather display");// Replace with physical weather display code here.
        MeteoPrint::printHourly(
            Serial,
            hourly,
            OpenMeteoAppConfig::HOURLY_DISPLAY_COUNT);
        break;
    }

    default:
        Serial.println("Invalid weather screen mode");
        return false;
    }

    displayedWeatherMode = mode;
    displayPhase = DisplayPhase::Weather;
    displayUntil = millis() + WEATHER_SCREEN_DURATION_MS;
    return true;
}
bool showNextWeatherScreen() {
    switch (weatherModeAfterClock) {
    case WeatherRequestMode::Current:
        if (showWeatherScreen(WeatherRequestMode::Current)) {
            return true;
        }

        if (showWeatherScreen(WeatherRequestMode::Hourly)) {
            return true;
        }

        return showWeatherScreen(WeatherRequestMode::Hourly);

    case WeatherRequestMode::Hourly:
        if (showWeatherScreen(WeatherRequestMode::Hourly)) {
            return true;
        }

        if (showWeatherScreen(WeatherRequestMode::Current)) {
            return true;
        }

        return showWeatherScreen(WeatherRequestMode::Daily);

    case WeatherRequestMode::Daily:
        if (showWeatherScreen(WeatherRequestMode::Daily)) {
            return true;
        }

        if (showWeatherScreen(WeatherRequestMode::Daily)) {
            return true;
        }

        return showWeatherScreen(WeatherRequestMode::Current);

    default:
        return false;
    }
}

// Switch between displays
void updateDisplay() {
    if (static_cast<int32_t>(millis() - displayUntil) < 0) {
        return;
    }

    switch (displayPhase) {
    case DisplayPhase::Clock:
        if (!showNextWeatherScreen()) {
            // Keep the current clock phase if no weather data is available.
            showClockScreen();
        }

        break;

    case DisplayPhase::Weather:
        switch (displayedWeatherMode) {
        case WeatherRequestMode::Current:
            weatherModeAfterClock = WeatherRequestMode::Hourly;
            showClockScreen();
            break;

        case WeatherRequestMode::Hourly:
            weatherModeAfterClock = WeatherRequestMode::Daily;
            showClockScreen();
            break;

        case WeatherRequestMode::Daily:
            weatherModeAfterClock = WeatherRequestMode::Current;
            showClockScreen();
            break;

        default:
            weatherModeAfterClock = WeatherRequestMode::Current;
            showClockScreen();
            break;
        }

        break;

    default:
        weatherModeAfterClock = WeatherRequestMode::Current;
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

    //weather.begin(secureClient);   // location, timezone from config
    //weather.setCACert(rootCA);

    // No CA certificate is loaded in this example. Use setCACert() for production.
    secureClient.setInsecure();
    weather.begin(secureClient);
    weather.setTimeout(OpenMeteoAppConfig::HTTP_TIMEOUT_MS);

    localDateTime.configureTimeSync(
        OpenMeteoAppConfig::NTP_SERVER,
        OpenMeteoAppConfig::TZ_INFO,
        OpenMeteoAppConfig::TIME_SYNC_INTERVAL_MS);

    displayPhase = DisplayPhase::Clock;
    displayUntil = millis() + CLOCK_SCREEN_DURATION_MS;

    /*UPDATE TASK*/
    const uint32_t now = millis();
    weatherGet.setNextFetchTimes(
        now,
        now + OpenMeteoAppConfig::INITIAL_HOURLY_DELAY_MS,
        now + OpenMeteoAppConfig::INITIAL_DAILY_DELAY_MS);

    Serial.println("Weather service initialized");
}
void loop() {
    handleWiFi();

    if (WiFi.status() == WL_CONNECTED) {
        localDateTime.updateTimeSync();

        weatherGet.updateCurrentWeather();
        weatherGet.updateHourlyWeather();
        weatherGet.updateDailyWeather();
    }

    updateDisplay();
}