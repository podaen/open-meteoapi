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
const char* WIFI_SSID = "YOUR_SSID";//YOUR_SSID
const char* WIFI_PASS = "YOUR_PASSWORD";//YOUR_PASSWORD
constexpr uint32_t WIFI_RETRY_MS = 10000;
bool wasConnected = false;
bool timeConfigured = false;
uint32_t lastWifiAttempt = 0;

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

uint32_t nextCurrentSimpleplotAt = 0;
uint32_t nextHourlySimpleplotAt = 0;
uint32_t nextDailySimpleplotAt = 0;
uint32_t PlotDelay = 10000UL;

bool EnabledCurrentWeatherData;
bool EnabledHourlyWeatherData;
bool EnabledDailyWeatherData;

const char* const DAYS_OF_THE_WEEK[7] = {
    "Su", "Mo", "Tu", "We", "Th", "Fr", "Sa"
};

void printLocalTime() {
    struct tm timeInfo;

    if (!getLocalTime(&timeInfo, 1000)) {
        Serial.println("Current time is not available");
        return;
    }

    char timeText[24];
    strftime(timeText, sizeof(timeText), "%Y-%m-%d %H:%M:%S", &timeInfo);

    Serial.print("Current local time: ");
    Serial.print(DAYS_OF_THE_WEEK[timeInfo.tm_wday]);
    Serial.print(", ");
    Serial.println(timeText);
}
void PlotDailyWeatherAndTime() {
    if (!EnabledDailyWeatherData) {
        return;
    }
    if (!hasDailyWeatherData ||
        !isDue(nextDailySimpleplotAt)) {
        return;
    }

    nextDailySimpleplotAt = millis() + PlotDelay;

    Serial.println();
    Serial.println("Plot Daily weather data:");

    for (uint8_t i = 0; i < OpenMeteoAppConfig::DAILY_GET_COUNT; ++i) {
        const OpenMeteoDailyData& day = dailyData[i];

        Serial.print("Day ");
        Serial.println(i + 1);

        Serial.print("Date: ");
        Serial.println(day.date);

        Serial.print("Sunrise: ");
        Serial.println(day.sunrise);

        Serial.print("Sunset: ");
        Serial.println(day.sunset);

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
    printLocalTime();

    // Add physical plot/display code here.
}
void PlotCurrentWeatherAndTime() {
    if (!EnabledCurrentWeatherData) {
        return;
    }
    if (!hasCurrentWeatherData ||
        !isDue(nextCurrentSimpleplotAt)) {
        return;
    }

    nextCurrentSimpleplotAt = millis() + PlotDelay;

    Serial.println();
    Serial.println("Plot Current weather data:");

    Serial.print("Time: ");
    Serial.println(currentData.time);

    Serial.print("Temperature: ");
    Serial.println(currentData.temperature);

    Serial.print("Relative humidity: ");
    Serial.println(currentData.relativeHumidity);

    Serial.print("Apparent temperature: ");
    Serial.println(currentData.apparentTemperature);

    Serial.print("Weather code: ");
    Serial.println(currentData.weatherCode);

    Serial.print("Rain: ");
    Serial.println(currentData.rain);

    Serial.print("Snowfall: ");
    Serial.println(currentData.snowfall);

    Serial.print("Wind speed: ");
    Serial.println(currentData.windSpeed);

    Serial.print("Wind direction: ");
    Serial.println(currentData.windDirection);

    Serial.print("Wind gusts: ");
    Serial.println(currentData.windGusts);

    printLocalTime();

    // Add physical plot/display code here.
}
void PlotHourlyWeatherAndTime() {
    if (!EnabledHourlyWeatherData) {
        return;
    }
    if (!hasHourlyWeatherData ||
        !isDue(nextHourlySimpleplotAt)) {
        return;
    }

    nextHourlySimpleplotAt = millis() + PlotDelay;

    Serial.println();
    Serial.println("Plot Hourly weather data:");

    for (uint8_t i = 0; i < OpenMeteoAppConfig::HOURLY_GET_COUNT; ++i) {
        const OpenMeteoHourlyData& hour = hourlyData[i];

        Serial.print("Hour ");
        Serial.println(i + 1);

        Serial.print("Time: ");
        Serial.println(hour.time);

        Serial.print("Temperature: ");
        Serial.println(hour.temperature);

        Serial.print("Relative humidity: ");
        Serial.println(hour.relativeHumidity);

        Serial.print("Weather code: ");
        Serial.println(hour.weatherCode);

        Serial.print("Rain: ");
        Serial.println(hour.rain);

        Serial.print("Snowfall: ");
        Serial.println(hour.snowfall);

        Serial.print("Cloud cover: ");
        Serial.println(hour.cloudCover);

        Serial.print("Wind speed: ");
        Serial.println(hour.windSpeed);

        Serial.print("Wind direction: ");
        Serial.println(hour.windDirection);

        Serial.print("Wind gusts: ");
        Serial.println(hour.windGusts);

        Serial.println();
    }

    printLocalTime();

    // Add physical plot/display code here.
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

    //weather.begin(secureClient);   // location, timezone from config
    //weather.setCACert(rootCA);

    // No CA certificate is loaded in this example. Use setCACert() for production.
    secureClient.setInsecure();
    weather.begin(secureClient);
    weather.setTimeout(OpenMeteoAppConfig::HTTP_TIMEOUT_MS);

    //weather.interval = 15000;

    Serial.println("Weather service initialized");
}
void loop() {
    handleWiFi();

    if (WiFi.status() != WL_CONNECTED) {
        return;
    }

    updateWeatherData(true, false, false);
    PlotCurrentWeatherAndTime();
    PlotHourlyWeatherAndTime();
    PlotDailyWeatherAndTime();
}