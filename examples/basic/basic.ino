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
#include <open_meteoapi_config.h>

/*Wi-Fi*/
const char* WIFI_SSID = "YOUR_SSID";//"YOUR_SSID";
const char* WIFI_PASS = "YOUR_PASSWORD";//"YOUR_PASSWORD";
constexpr uint32_t WIFI_RETRY_MS = 10000;

/*Time*/
const char* NTP_SERVER = "pool.ntp.org";
const char* TZ_INFO = "CET-1CEST,M3.5.0,M10.5.0/3"; // Europe/Berlin
constexpr uint32_t TIME_PRINT_MS = 1000;

/*Polling intervals*/
constexpr uint32_t CURRENT_INTERVAL_MS = 60000;
constexpr uint32_t HOURLY_INTERVAL_MS = 900000;
constexpr uint32_t DAILY_INTERVAL_MS = 3600000;

/*Request sizes*/
constexpr uint8_t HOURLY_PRINT_COUNT = 6;
constexpr uint8_t DAILY_PRINT_COUNT = 3;
constexpr uint16_t HTTP_TIMEOUT_MS = 8000;

WiFiClientSecure secureClient;
open_meteoapi weather;

OpenMeteoCurrentData currentData;
OpenMeteoHourlyData hourlyData[HOURLY_PRINT_COUNT];
OpenMeteoDailyData dailyData[DAILY_PRINT_COUNT];

uint32_t lastWifiAttempt = 0;
uint32_t lastTimePrint = 0;
uint32_t lastCurrentRun = 0;
uint32_t lastHourlyRun = 0;
uint32_t lastDailyRun = 0;
bool wasConnected = false;
bool timeConfigured = false;

// Returns true when the task is due and marks it as run.
bool isDue(uint32_t& lastRun, uint32_t intervalMs) {
    const uint32_t now = millis();
    if (lastRun != 0 && static_cast<uint32_t>(now - lastRun) < intervalMs) {
        return false;
    }
    lastRun = now;
    return true;
}

const char* const DAYS_OF_THE_WEEK[7] = {
    "Su", "Mo", "Tu", "We", "Th", "Fr", "Sa"
};

// Reads the local time without waiting for NTP (timeout 0).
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

void printCurrent() {
    Serial.println("--- Current weather ---");
    Serial.print("Time: ");        Serial.println(currentData.time);
    Serial.print("Temperature: "); Serial.println(currentData.temperature, 1);
    Serial.print("Humidity: ");    Serial.println(currentData.relativeHumidity, 0);
    Serial.print("Weather code: "); Serial.println(currentData.weatherCode);
    Serial.print("Rain: ");        Serial.println(currentData.rain, 1);
    Serial.print("Snowfall: ");    Serial.println(currentData.snowfall, 1);
}

void printHourly() {
    Serial.println("--- Hourly forecast ---");
    for (uint8_t i = 0; i < HOURLY_PRINT_COUNT; ++i) {
        Serial.print(hourlyData[i].time);
        Serial.print(" | T: ");    Serial.print(hourlyData[i].temperature, 1);
        Serial.print(" | Rain: "); Serial.print(hourlyData[i].rain, 1);
        Serial.print(" | Snow: "); Serial.print(hourlyData[i].snowfall, 1);
        Serial.print(" | Hum: ");  Serial.println(hourlyData[i].relativeHumidity, 0);
    }
}

void printDaily() {
    Serial.println("--- Daily forecast ---");
    for (uint8_t i = 0; i < DAILY_PRINT_COUNT; ++i) {
        Serial.print(dailyData[i].date);
        Serial.print(" | Min: ");    Serial.print(dailyData[i].temperatureMin, 1);
        Serial.print(" | Max: ");    Serial.print(dailyData[i].temperatureMax, 1);
        Serial.print(" | Rain: ");   Serial.print(dailyData[i].rainSum, 1);
        Serial.print(" | Sunrise: "); Serial.print(dailyData[i].sunrise);
        Serial.print(" | Sunset: ");  Serial.println(dailyData[i].sunset);
    }
}

void fetchCurrent() {
    const int result = weather.getCurrent(&currentData);
    if (result == 0) {
        printCurrent();
    }
    else {
        Serial.print("Current request failed: ");
        Serial.print(result);
        Serial.print(" (");
        Serial.print(weather.lastErrorMessage());
        Serial.println(")");
    }
}

void fetchHourly() {
    const int result = weather.getHourly(hourlyData, HOURLY_PRINT_COUNT);
    if (result == 0) {
        printHourly();
    }
    else {
        Serial.print("Hourly request failed: ");
        Serial.print(result);
        Serial.print(" (");
        Serial.print(weather.lastErrorMessage());
        Serial.println(")");
    }
}

void fetchDaily() {
    const int result = weather.getDaily(dailyData, DAILY_PRINT_COUNT);
    if (result == 0) {
        printDaily();
    }
    else {
        Serial.print("Daily request failed: ");
        Serial.print(result);
        Serial.print(" (");
        Serial.print(weather.lastErrorMessage());
        Serial.println(")");
    }
}

// Starts Wi-Fi and retries without blocking the loop.
void handleWiFi() {
    const bool connected = WiFi.status() == WL_CONNECTED;

    if (connected != wasConnected) {
        wasConnected = connected;
        if (connected) {
            Serial.print("WiFi connected, IP: ");
            Serial.println(WiFi.localIP());

            // Starts SNTP in the background. getLocalTime() does not wait for it.
            configTzTime(TZ_INFO, NTP_SERVER);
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

    // No CA certificate is loaded in this example. Use setCACert() for production.
    secureClient.setInsecure();
    weather.begin(secureClient);
    weather.setTimeout(HTTP_TIMEOUT_MS);

    Serial.println("Open-Meteo non-blocking example started");
}

void loop() {
    handleWiFi();

    if (WiFi.status() != WL_CONNECTED) {
        return;
    }

    if (timeConfigured && isDue(lastTimePrint, TIME_PRINT_MS)) {
        printTime();
    }

    if (isDue(lastCurrentRun, CURRENT_INTERVAL_MS)) {
        fetchCurrent();
    }

    if (isDue(lastHourlyRun, HOURLY_INTERVAL_MS)) {
        fetchHourly();
    }

    if (isDue(lastDailyRun, DAILY_INTERVAL_MS)) {
        fetchDaily();
    }
}