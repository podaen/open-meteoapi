/*
 Name:		basic multie-locations.ino
 Created:	10/20/2026 7:39:39 AM
 Description: Non-blocking Open-Meteo example. Serial output only.
 Author:	Davy P.
*/

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <time.h>
#include <JsonListener.h>
#include <JsonStreamingParser.h>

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
bool wasConnected = false;
bool timeConfigured = false;
uint32_t lastWifiAttempt = 0;

WiFiClientSecure secureClient;

LocalDateTime timeData;
open_meteoapi weather;
OpenMeteoGet weatherData(weather);

uint32_t nextCurrentplotAt = 0;
uint32_t nextHourlyplotAt = 0;
uint32_t nextDailyplotAt = 0;
uint32_t PlotDelay = OpenMeteoAppConfig::LOCATION_ROTATION_INTERVAL_MS;  //If it only need to plot once than should be the same

uint8_t activeLocationIndex = 0;
uint32_t nextLocationRotationAt = 0;
uint8_t lastPlottedCurrentLocationIndex = 0xFF;

void printLocalTime() {
    LocalDateTimeData dateTime;

    if (!timeData.getLocalDateTime(dateTime, 1000)) {
        Serial.println("Current time is not available");
        return;
    }

    Serial.print("Current local time: ");
    Serial.print(OpenMeteoAppConfig::DAYS_OF_THE_WEEK[dateTime.weekday]);
    Serial.print(", ");
    Serial.print(dateTime.date);
    Serial.print(" ");
    Serial.print(dateTime.hour);
    Serial.print(":");
    Serial.print(dateTime.minute);
    Serial.print(":");
    Serial.println(dateTime.second);
}

void PlotCurrentWeatherAndTime() {

    if (!weatherData.hasCurrentWeatherData() ||
        !weatherData.isDue(nextCurrentplotAt)) {
        return;
    }

    nextCurrentplotAt = millis() + PlotDelay;

    const auto& location = OpenMeteoAppConfig::LOCATIONS[activeLocationIndex];

    const OpenMeteoCurrentData& current = weatherData.currentData();

    //MeteoPrint::printCurrent(Serial, current);//prints evrything that is enabled in the config

    Serial.println();
    Serial.println("Plot Current weather data:");

    Serial.print("Location: ");
    Serial.println(location.name);

    Serial.print("Time: ");
    Serial.println(current.time);

    Serial.print("Temperature: ");
    Serial.println(current.temperature);

    Serial.print("Relative humidity: ");
    Serial.println(current.relativeHumidity);

    Serial.print("Apparent temperature: ");
    Serial.println(current.apparentTemperature);

    Serial.print("Weather code: ");
    Serial.println(current.weatherCode);

    Serial.print("Rain: ");
    Serial.println(current.rain);

    Serial.print("Snowfall: ");
    Serial.println(current.snowfall);

    Serial.print("Wind speed: ");
    Serial.println(current.windSpeed);

    Serial.print("Wind direction: ");
    Serial.println(current.windDirection);

    Serial.print("Wind gusts: ");
    Serial.println(current.windGusts);

    printLocalTime();

    // Add physical plot/display code here.
}
void PlotHourlyWeatherAndTime() {

    if (!weatherData.hasHourlyWeatherData() ||
        !weatherData.isDue(nextHourlyplotAt)) {
        return;
    }

    nextHourlyplotAt = millis() + PlotDelay;

    const auto& location = OpenMeteoAppConfig::LOCATIONS[activeLocationIndex];

    Serial.println();
    Serial.println("Plot Hourly weather data:");

    Serial.print("Location: ");
    Serial.println(location.name);

    for (uint8_t i = 0; i < OpenMeteoAppConfig::HOURLY_DISPLAY_COUNT; ++i) {
        const OpenMeteoHourlyData* hourly = weatherData.hourlyData();

        //MeteoPrint::printHourly(Serial,hourly,OpenMeteoAppConfig::HOURLY_DISPLAY_COUNT);//prints evrything that is enabled in the config

        Serial.print("Hour ");
        Serial.println(i + 1);

        Serial.print("Time: ");
        Serial.println(hourly[i].time);

        Serial.print("Temperature: ");
        Serial.println(hourly[i].temperature);

        Serial.print("Relative humidity: ");
        Serial.println(hourly[i].relativeHumidity);

        Serial.print("Weather code: ");
        Serial.println(hourly[i].weatherCode);

        Serial.print("Rain: ");
        Serial.println(hourly[i].rain);

        Serial.print("Snowfall: ");
        Serial.println(hourly[i].snowfall);

        Serial.print("Cloud cover: ");
        Serial.println(hourly[i].cloudCover);

        Serial.print("Wind speed: ");
        Serial.println(hourly[i].windSpeed);

        Serial.print("Wind direction: ");
        Serial.println(hourly[i].windDirection);

        Serial.print("Wind gusts: ");
        Serial.println(hourly[i].windGusts);

        Serial.println();
    }

    printLocalTime();

    // Add physical plot/display code here.
}
void PlotDailyWeatherAndTime() {

    if (!weatherData.hasDailyWeatherData() ||
        !weatherData.isDue(nextDailyplotAt)) {
        return;
    }

    nextDailyplotAt = millis() + PlotDelay;

    const auto& location = OpenMeteoAppConfig::LOCATIONS[activeLocationIndex];

    Serial.println();
    Serial.println("Plot Daily weather data:");

    Serial.print("Location: ");
    Serial.println(location.name);

    for (uint8_t i = 0; i < OpenMeteoAppConfig::DAILY_DISPLAY_COUNT; ++i) {
        const OpenMeteoDailyData* daily = weatherData.dailyData();

        //MeteoPrint::printDaily(Serial,daily,OpenMeteoAppConfig::DAILY_DISPLAY_COUNT);//prints evrything that is enabled in the config

        Serial.print("Day ");
        Serial.println(i + 1);

        Serial.print("Date: ");
        Serial.println(daily[i].date);

        Serial.print("Sunrise: ");
        Serial.println(daily[i].sunrise);

        Serial.print("Sunset: ");
        Serial.println(daily[i].sunset);

        Serial.print("Weather code: ");
        Serial.println(daily[i].weatherCode);

        Serial.print("Temperature maximum: ");
        Serial.println(daily[i].temperatureMax);

        Serial.print("Temperature minimum: ");
        Serial.println(daily[i].temperatureMin);

        Serial.print("Rain sum: ");
        Serial.println(daily[i].rainSum);

        Serial.print("Wind speed maximum: ");
        Serial.println(daily[i].windSpeedMax);

        Serial.println();
    }

    printLocalTime();

    // Add physical plot/display code here.
}

void selectLocation(uint8_t index) {
    if (index >= OpenMeteoAppConfig::LOCATION_COUNT) {
        return;
    }

    activeLocationIndex = index;
    lastPlottedCurrentLocationIndex = 0xFF;

    const auto& location = OpenMeteoAppConfig::LOCATIONS[activeLocationIndex];

    weather.begin(
        secureClient,
        location.latitude,
        location.longitude,
        location.timezone);

    weatherData.setNextCurrentFetchAt(0);//it needs to download the weather data evry location change
    weatherData.setNextDailyFetchAt(0);
    weatherData.setNextHourlyFetchAt(0);

    nextLocationRotationAt = millis() + OpenMeteoAppConfig::LOCATION_ROTATION_INTERVAL_MS;

    Serial.println();
    Serial.print("Active location: ");
    Serial.println(location.name);
}
void updateActiveLocation() {
    if (!weatherData.isDue(nextLocationRotationAt)) {
        return;
    }

    uint8_t nextIndex = activeLocationIndex + 1;

    if (nextIndex >= OpenMeteoAppConfig::LOCATION_COUNT) {
        nextIndex = 0;
    }

    selectLocation(nextIndex);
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
    Serial.println();
    Serial.println("WiFi connected");

    //weather.begin(secureClient,OpenMeteoAppConfig::LOCATIONS[ACTIVE_LOCATION].latitude,OpenMeteoAppConfig::LOCATIONS[ACTIVE_LOCATION].longitude,OpenMeteoAppConfig::LOCATIONS[ACTIVE_LOCATION].timezone);
    //weather.setCACert(rootCA);

    // No CA certificate is loaded in this example. Use setCACert() for production.
    secureClient.setInsecure();
    weather.setTimeout(OpenMeteoAppConfig::HTTP_TIMEOUT_MS);
    selectLocation(0);

    timeData.configureTimeSync(
        OpenMeteoAppConfig::NTP_SERVER,
        OpenMeteoAppConfig::TZ_INFO,
        OpenMeteoAppConfig::TIME_SYNC_INTERVAL_MS);

    Serial.println("Weather service initialized");
}
void loop() {
    handleWiFi();

    if (WiFi.status() != WL_CONNECTED) {
        return;
    }

    timeData.updateTimeSync();

    updateActiveLocation();

    weatherData.updateAllWeatherData(true, false, false);

    PlotCurrentWeatherAndTime();
    PlotHourlyWeatherAndTime();
    PlotDailyWeatherAndTime();
}