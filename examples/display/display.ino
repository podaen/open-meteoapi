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
void printTime() {
    struct tm timeInfo = {};
    if (!getLocalTime(&timeInfo, 0)) {
        return;
    }

    if (timeInfo.tm_wday < 0 || timeInfo.tm_wday >= 7) {
        return;
    }

    char dateText[16];
    char timeText[16];
    strftime(dateText, sizeof(dateText), "%d-%m-%Y", &timeInfo);
    strftime(timeText, sizeof(timeText), "%H:%M:%S", &timeInfo);

    Serial.print("Time: ");
    Serial.print(timeText);
    Serial.print(" | Day: ");
    Serial.print(DAYS_OF_THE_WEEK[timeInfo.tm_wday]);
    Serial.print(" | Date: ");
    Serial.println(dateText);
}

// Checks the Config.h if field is enabled
void printIfEnabled(const OpenMeteoConfig::VariableOption* fields, uint8_t index, const char* label, const char* value) {
    if (fields[index].enabled) {
        Serial.print(label);
        Serial.print(value);
        Serial.print(" | ");
    }
}
void printIfEnabled(const OpenMeteoConfig::VariableOption* fields, uint8_t index, const char* label, float value, uint8_t digits) {
    if (fields[index].enabled) {
        Serial.print(label);
        Serial.print(value, digits);
        Serial.print(" | ");
    }
}
void printIfEnabled(const OpenMeteoConfig::VariableOption* fields, uint8_t index, const char* label, int value) {
    if (fields[index].enabled) {
        Serial.print(label);
        Serial.print(value);
        Serial.print(" | ");
    }
}

// Print weather data
void printCurrent() {
    Serial.println("--- Current weather ---");

    printIfEnabled(OpenMeteoConfig::CURRENT_FIELDS, 0, "Temperature: ", currentData.temperature, 1);
    printIfEnabled(OpenMeteoConfig::CURRENT_FIELDS, 1, "Relative humidity: ", currentData.relativeHumidity, 0);
    printIfEnabled(OpenMeteoConfig::CURRENT_FIELDS, 2, "Apparent temperature: ", currentData.apparentTemperature, 1);
    printIfEnabled(OpenMeteoConfig::CURRENT_FIELDS, 3, "Is day: ", currentData.isDay);
    printIfEnabled(OpenMeteoConfig::CURRENT_FIELDS, 4, "Precipitation: ", currentData.precipitation, 1);
    printIfEnabled(OpenMeteoConfig::CURRENT_FIELDS, 5, "Rain: ", currentData.rain, 1);
    printIfEnabled(OpenMeteoConfig::CURRENT_FIELDS, 6, "Showers: ", currentData.showers, 1);
    printIfEnabled(OpenMeteoConfig::CURRENT_FIELDS, 7, "Snowfall: ", currentData.snowfall, 1);
    printIfEnabled(OpenMeteoConfig::CURRENT_FIELDS, 8, "Snow depth: ", currentData.snowDepth, 1);
    printIfEnabled(OpenMeteoConfig::CURRENT_FIELDS, 9, "Weather code: ", currentData.weatherCode);
    printIfEnabled(OpenMeteoConfig::CURRENT_FIELDS, 10, "Cloud cover: ", currentData.cloudCover, 1);
    printIfEnabled(OpenMeteoConfig::CURRENT_FIELDS, 11, "Pressure MSL: ", currentData.pressureMsl, 1);
    printIfEnabled(OpenMeteoConfig::CURRENT_FIELDS, 12, "Surface pressure: ", currentData.surfacePressure, 1);
    printIfEnabled(OpenMeteoConfig::CURRENT_FIELDS, 13, "Wind speed: ", currentData.windSpeed, 1);
    printIfEnabled(OpenMeteoConfig::CURRENT_FIELDS, 14, "Wind direction: ", currentData.windDirection, 1);
    printIfEnabled(OpenMeteoConfig::CURRENT_FIELDS, 15, "Wind gusts: ", currentData.windGusts, 1);

    Serial.println();
}
void printHourly() {
    Serial.println("--- Hourly forecast ---");

    for (uint8_t i = 0; i < HOURLY_PRINT_COUNT; ++i) {
        Serial.print("Time: ");
        Serial.println(hourlyData[i].time);

        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 0, "Temperature: ", hourlyData[i].temperature, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 1, "Relative humidity: ", hourlyData[i].relativeHumidity, 0);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 2, "Dew point: ", hourlyData[i].dewPoint, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 3, "Apparent temperature: ", hourlyData[i].apparentTemperature, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 4, "Precipitation probability: ", hourlyData[i].precipitationProbability, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 5, "Precipitation: ", hourlyData[i].precipitation, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 6, "Rain: ", hourlyData[i].rain, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 7, "Showers: ", hourlyData[i].showers, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 8, "Snowfall: ", hourlyData[i].snowfall, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 9, "Snow depth: ", hourlyData[i].snowDepth, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 10, "Weather code: ", hourlyData[i].weatherCode);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 11, "Pressure MSL: ", hourlyData[i].pressureMsl, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 12, "Surface pressure: ", hourlyData[i].surfacePressure, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 13, "Cloud cover: ", hourlyData[i].cloudCover, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 14, "Cloud cover low: ", hourlyData[i].cloudCoverLow, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 15, "Cloud cover mid: ", hourlyData[i].cloudCoverMid, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 16, "Cloud cover high: ", hourlyData[i].cloudCoverHigh, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 17, "Visibility: ", hourlyData[i].visibility, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 18, "Evapotranspiration: ", hourlyData[i].evapotranspiration, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 19, "ET0 FAO evapotranspiration: ", hourlyData[i].et0FaoEvapotranspiration, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 20, "Vapour pressure deficit: ", hourlyData[i].vapourPressureDeficit, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 21, "Wind speed: ", hourlyData[i].windSpeed, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 22, "Wind speed at 80 m: ", hourlyData[i].windSpeed80m, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 23, "Wind speed at 120 m: ", hourlyData[i].windSpeed120m, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 24, "Wind speed at 180 m: ", hourlyData[i].windSpeed180m, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 25, "Wind direction: ", hourlyData[i].windDirection, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 26, "Wind direction at 80 m: ", hourlyData[i].windDirection80m, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 27, "Wind direction at 120 m: ", hourlyData[i].windDirection120m, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 28, "Wind direction at 180 m: ", hourlyData[i].windDirection180m, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 29, "Wind gusts: ", hourlyData[i].windGusts, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 30, "Is day: ", hourlyData[i].isDay);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 31, "Shortwave radiation: ", hourlyData[i].shortwaveRadiation, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 32, "Direct radiation: ", hourlyData[i].directRadiation, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 33, "Diffuse radiation: ", hourlyData[i].diffuseRadiation, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 34, "Direct normal irradiance: ", hourlyData[i].directNormalIrradiance, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 35, "Global tilted irradiance: ", hourlyData[i].globalTiltedIrradiance, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 36, "Terrestrial radiation: ", hourlyData[i].terrestrialRadiation, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 37, "UV index: ", hourlyData[i].uvIndex, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 38, "UV index clear sky: ", hourlyData[i].uvIndexClearSky, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 39, "Soil temperature 0 cm: ", hourlyData[i].soilTemperature0cm, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 40, "Soil temperature 6 cm: ", hourlyData[i].soilTemperature6cm, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 41, "Soil temperature 18 cm: ", hourlyData[i].soilTemperature18cm, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 42, "Soil temperature 54 cm: ", hourlyData[i].soilTemperature54cm, 1);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 43, "Soil moisture 0-1 cm: ", hourlyData[i].soilMoisture0To1cm, 3);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 44, "Soil moisture 1-3 cm: ", hourlyData[i].soilMoisture1To3cm, 3);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 45, "Soil moisture 3-9 cm: ", hourlyData[i].soilMoisture3To9cm, 3);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 46, "Soil moisture 9-27 cm: ", hourlyData[i].soilMoisture9To27cm, 3);
        printIfEnabled(OpenMeteoConfig::HOURLY_FIELDS, 47, "Soil moisture 27-81 cm: ", hourlyData[i].soilMoisture27To81cm, 3);

        Serial.println();
    }
}
void printDaily() {
    Serial.println("--- Daily forecast ---");

    for (uint8_t i = 0; i < DAILY_PRINT_COUNT; ++i) {
        Serial.print("Date: ");
        Serial.println(dailyData[i].date);

        printIfEnabled(OpenMeteoConfig::DAILY_FIELDS, 0, "Weather code: ", dailyData[i].weatherCode);
        printIfEnabled(OpenMeteoConfig::DAILY_FIELDS, 1, "Temperature maximum: ", dailyData[i].temperatureMax, 1);
        printIfEnabled(OpenMeteoConfig::DAILY_FIELDS, 2, "Temperature minimum: ", dailyData[i].temperatureMin, 1);
        printIfEnabled(OpenMeteoConfig::DAILY_FIELDS, 3, "Apparent temperature maximum: ", dailyData[i].apparentTemperatureMax, 1);
        printIfEnabled(OpenMeteoConfig::DAILY_FIELDS, 4, "Apparent temperature minimum: ", dailyData[i].apparentTemperatureMin, 1);
        printIfEnabled(OpenMeteoConfig::DAILY_FIELDS, 5, "Sunrise: ", dailyData[i].sunrise);
        printIfEnabled(OpenMeteoConfig::DAILY_FIELDS, 6, "Sunset: ", dailyData[i].sunset);
        printIfEnabled(OpenMeteoConfig::DAILY_FIELDS, 7, "Daylight duration: ", dailyData[i].daylightDuration, 1);
        printIfEnabled(OpenMeteoConfig::DAILY_FIELDS, 8, "Sunshine duration: ", dailyData[i].sunshineDuration, 1);
        printIfEnabled(OpenMeteoConfig::DAILY_FIELDS, 9, "Precipitation sum: ", dailyData[i].precipitationSum, 1);
        printIfEnabled(OpenMeteoConfig::DAILY_FIELDS, 10, "Rain sum: ", dailyData[i].rainSum, 1);
        printIfEnabled(OpenMeteoConfig::DAILY_FIELDS, 11, "Showers sum: ", dailyData[i].showersSum, 1);
        printIfEnabled(OpenMeteoConfig::DAILY_FIELDS, 12, "Snowfall sum: ", dailyData[i].snowfallSum, 1);
        printIfEnabled(OpenMeteoConfig::DAILY_FIELDS, 13, "Precipitation hours: ", dailyData[i].precipitationHours, 1);
        printIfEnabled(OpenMeteoConfig::DAILY_FIELDS, 14, "Precipitation probability maximum: ", dailyData[i].precipitationProbabilityMax, 1);
        printIfEnabled(OpenMeteoConfig::DAILY_FIELDS, 15, "Precipitation probability mean: ", dailyData[i].precipitationProbabilityMean, 1);
        printIfEnabled(OpenMeteoConfig::DAILY_FIELDS, 16, "Shortwave radiation sum: ", dailyData[i].shortwaveRadiationSum, 1);
        printIfEnabled(OpenMeteoConfig::DAILY_FIELDS, 17, "ET0 FAO evapotranspiration: ", dailyData[i].et0FaoEvapotranspiration, 1);
        printIfEnabled(OpenMeteoConfig::DAILY_FIELDS, 18, "UV index maximum: ", dailyData[i].uvIndexMax, 1);
        printIfEnabled(OpenMeteoConfig::DAILY_FIELDS, 19, "UV index clear sky maximum: ", dailyData[i].uvIndexClearSkyMax, 1);
        printIfEnabled(OpenMeteoConfig::DAILY_FIELDS, 20, "Wind speed maximum: ", dailyData[i].windSpeedMax, 1);
        printIfEnabled(OpenMeteoConfig::DAILY_FIELDS, 21, "Wind gusts maximum: ", dailyData[i].windGustsMax, 1);
        printIfEnabled(OpenMeteoConfig::DAILY_FIELDS, 22, "Wind direction dominant: ", dailyData[i].windDirectionDominant, 1);
        printIfEnabled(OpenMeteoConfig::DAILY_FIELDS, 23, "Moon phase: ", dailyData[i].moonPhase, 2);
        printIfEnabled(OpenMeteoConfig::DAILY_FIELDS, 24, "Moonrise: ", dailyData[i].moonrise);
        printIfEnabled(OpenMeteoConfig::DAILY_FIELDS, 25, "Moonset: ", dailyData[i].moonset);

        Serial.println();
    }
}

// Get weather data
bool GetCurrentWeather() {
    Serial.println("Starting current weather request...");
    //Serial.printf(
    //    "Wi-Fi status: %d, IP: %s\n",
    //    WiFi.status(),
    //    WiFi.localIP().toString().c_str());

    const uint32_t started = millis();
    const int result = weather.getCurrent(&currentData);

    Serial.printf("Current weather request returned after %lu ms\n", millis() - started);

    if (result != 0) {
        Serial.printf("Current weather request failed (%d): %s\n", result, weather.lastErrorMessage());
        return false;
    }

    if (currentData.time[0] == '\0') {
        Serial.println("Current weather request returned no data");
        return false;
    }

    printCurrent();
    return true;
}
bool GetHourlyWeather() {
    Serial.println("Starting hourly request...");

    //Serial.printf(
    //    "Wi-Fi status: %d, IP: %s\n",
    //    WiFi.status(),
    //    WiFi.localIP().toString().c_str());

    const uint32_t started = millis();
    const int result = weather.getHourly(hourlyData, HOURLY_PRINT_COUNT);

    Serial.printf("Hourly request returned after %lu ms\n", millis() - started);

    if (result != 0) {
        Serial.printf("Hourly request failed (%d): %s\n", result, weather.lastErrorMessage());
        return false;
    }

    if (result != 0) {
        Serial.printf("Hourly request failed (%d): %s\n", result, weather.lastErrorMessage());
        return false;
    }

    printHourly();
    return true;
}
bool GetDailyWeather() {
    Serial.println("Starting daily request...");
    //Serial.printf("Wi-Fi status: %d, IP: %s\n",
    //    WiFi.status(),
    //    WiFi.localIP().toString().c_str());

    const unsigned long started = millis();
    const int result = weather.getDaily(dailyData, DAILY_PRINT_COUNT);

    Serial.printf("Daily request returned after %lu ms\n", millis() - started);

    if (result != 0) {
        Serial.printf("Daily request failed (%d): %s\n", result, weather.lastErrorMessage());
        return false;
    }

    if (result != 0) {
        Serial.printf("Daily request failed (%d): %s\n", result, weather.lastErrorMessage());
        return false;
    }

    if (dailyData[0].date[0] == '\0') {
        Serial.println("Daily request returned no data");
        return false;
    }

    printDaily();
    return true;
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
        return GetDailyWeather();

    case WeatherRequestMode::Hourly:
        return GetHourlyWeather();

    default:
        Serial.println("Invalid weather request mode");
        return false;
    }
}
void updateWeatherData() {
    if (isDue(nextCurrentFetchAt)) {
        const bool succeeded = GetCurrentWeather();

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

    printTime();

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
