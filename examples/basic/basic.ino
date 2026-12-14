/*
 Name:		basic.ino
 Created:	10/20/2026 7:39:39 AM
 Description: Non-blocking Open-Meteo example. Serial output only.
 Author:	Davy P.
*/

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <time.h>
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
const char* WIFI_SSID = "YOUR_SSID";
const char* WIFI_PASS = "YOUR_PASSWORD";
constexpr uint32_t WIFI_RETRY_MS = 10000;
bool wasConnected = false;
bool timeConfigured = false;

WiFiClientSecure secureClient;
open_meteoapi weather;

OpenMeteoCurrentData currentData;
OpenMeteoHourlyData hourlyData[OpenMeteoAppConfig::HOURLY_PRINT_COUNT];
OpenMeteoDailyData dailyData[OpenMeteoAppConfig::DAILY_PRINT_COUNT];

uint32_t lastWifiAttempt = 0;
uint32_t lastTimePrint = 0;
uint32_t lastCurrentRun = 0;
uint32_t lastHourlyRun = 0;
uint32_t lastDailyRun = 0;


const char* const DAYS_OF_THE_WEEK[7] = {
    "Su", "Mo", "Tu", "We", "Th", "Fr", "Sa"
};

// Returns true when the task is due and marks it as run.
bool isTaskDue(uint32_t& lastRun, uint32_t intervalMs) {
    const uint32_t now = millis();

    if (lastRun != 0 &&
        static_cast<uint32_t>(now - lastRun) < intervalMs) {
        return false;
    }

    lastRun = now;
    return true;
}

void handleWiFi() {
    const bool connected = WiFi.status() == WL_CONNECTED;

    if (connected != wasConnected) {
        wasConnected = connected;
        if (connected) {
            Serial.print("WiFi connected, IP: ");
            Serial.println(WiFi.localIP());

            // Starts SNTP in the background. getLocalTime() does not wait for it.
            configTzTime(OpenMeteoAppConfig::TZ_INFO, OpenMeteoAppConfig::NTP_SERVER);
            timeConfigured = true;
        }
        else {
            Serial.println("WiFi disconnected");
        }
    }

    if (!connected && static_cast<uint32_t>(millis() - lastWifiAttempt) >= WIFI_RETRY_MS) {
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

    StartWeather();

    const uint32_t now = millis();
    lastCurrentRun = now;
    lastHourlyRun = now - OpenMeteoAppConfig::CURRENT_FETCH_INTERVAL_MS;
    lastDailyRun = now - OpenMeteoAppConfig::CURRENT_FETCH_INTERVAL_MS - OpenMeteoAppConfig::HOURLY_FETCH_INTERVAL_MS;
}

void loop() {
    handleWiFi();

    if (WiFi.status() != WL_CONNECTED) {
        return;
    }

    if (isTaskDue(lastCurrentRun, OpenMeteoAppConfig::CURRENT_FETCH_INTERVAL_MS)) {
        if (!GetCurrentWeather(weather, currentData)) {
            Serial.println("Current weather fetch skipped.");
        }
    }

    if (isTaskDue(lastHourlyRun, OpenMeteoAppConfig::HOURLY_FETCH_INTERVAL_MS)) {
        if (!GetHourlyWeather(
            weather,
            hourlyData,
            OpenMeteoAppConfig::HOURLY_PRINT_COUNT)) {
            Serial.println("Hourly weather fetch skipped.");
        }
    }

    if (isTaskDue(lastDailyRun, OpenMeteoAppConfig::DAILY_FETCH_INTERVAL_MS)) {
        if (!GetDailyWeather(
            weather,
            dailyData,
            OpenMeteoAppConfig::DAILY_PRINT_COUNT)) {
            Serial.println("Daily weather fetch skipped.");
        }
    }
}