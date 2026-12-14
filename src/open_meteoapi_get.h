/*
 Name:		open_meteoapi_get.h
 Description: Convenience functions for retrieving Open-Meteo weather data.
*/

#pragma once
#ifndef _open_meteoapi_get_h
#define _open_meteoapi_get_h

#include <WiFi.h>
#include <time.h>
#include <esp_sntp.h>
#include <open_meteoapi_print.h>
#include <open_meteoapi_config.h>
#include "open_meteoapi.h"

extern open_meteoapi weather;

extern OpenMeteoCurrentData currentData;
extern OpenMeteoHourlyData hourlyData[];
extern OpenMeteoDailyData dailyData[];

extern uint32_t nextCurrentFetchAt;
extern uint32_t nextHourlyFetchAt;
extern uint32_t nextDailyFetchAt;

extern bool hasCurrentWeatherData;
extern bool hasHourlyWeatherData;
extern bool hasDailyWeatherData;

extern bool EnabledCurrentWeatherData;
extern bool EnabledHourlyWeatherData;
extern bool EnabledDailyWeatherData;

inline bool isDue(uint32_t nextFetchAt) {
    if (nextFetchAt == 0) {
        return true;
    }

    return static_cast<int32_t>(millis() - nextFetchAt) >= 0;
}

inline void scheduleNextFetch(uint32_t& nextFetchAt,uint32_t fetchIntervalMs,bool requestSucceeded,uint32_t retryIntervalMs) {

    const uint32_t interval =
        requestSucceeded ? fetchIntervalMs : retryIntervalMs;

    nextFetchAt = millis() + interval;
}

inline bool& timeSynchronizedState() {
    static bool synchronized = false;
    return synchronized;
}

inline bool isTimeSynchronized() {
    return timeSynchronizedState();
}

inline void updateTimeSync(const char* ntpServer,const char* timeZoneInfo,uint32_t syncIntervalMs) {

    if (!timeSynchronizedState() &&
        sntp_get_sync_status() == SNTP_SYNC_STATUS_COMPLETED) {
        timeSynchronizedState() = true;
        Serial.println("Time synchronized");
        Serial.println();
    }

    static uint32_t nextTimeSyncAt = 0;

    if (WiFi.status() != WL_CONNECTED ||
        !isDue(nextTimeSyncAt)) {
        return;
    }

    Serial.println("Synchronizing time with NTP server...");
    configTzTime(timeZoneInfo, ntpServer);

    nextTimeSyncAt = millis() + syncIntervalMs;
}

inline bool GetCurrentWeather(open_meteoapi& weather, OpenMeteoCurrentData& data) {
    Serial.println();
    Serial.println("Starting current weather request...");

    const uint32_t started = millis();
    const int result = weather.getCurrent(&data);

    Serial.printf(
        "Current weather request returned after %lu ms\n",
        static_cast<unsigned long>(millis() - started));

    if (result != 0) {
        Serial.printf(
            "Current weather request failed (%d): %s\n",
            result,
            weather.lastErrorMessage());
        return false;
    }

    if (data.time[0] == '\0') {
        Serial.println("Current weather request returned no data");
        return false;
    }

    return true;
}

inline bool GetHourlyWeather(open_meteoapi& weather, OpenMeteoHourlyData* data, uint8_t count) {

    if (data == nullptr || count == 0) {
        Serial.println("Hourly weather request has invalid output data");
        return false;
    }

    Serial.println();
    Serial.println("Starting hourly weather request...");

    const uint32_t started = millis();
    const int result = weather.getHourly(data, count);

    Serial.printf(
        "Hourly weather request returned after %lu ms\n",
        static_cast<unsigned long>(millis() - started));

    if (result != 0) {
        Serial.printf(
            "Hourly weather request failed (%d): %s\n",
            result,
            weather.lastErrorMessage());
        return false;
    }

    if (data[0].time[0] == '\0') {
        Serial.println("Hourly weather request returned no data");
        return false;
    }

    return true;
}

inline bool GetDailyWeather(open_meteoapi& weather, OpenMeteoDailyData* data, uint8_t count) {

    if (data == nullptr || count == 0) {
        Serial.println("Daily weather request has invalid output data");
        return false;
    }

    Serial.println();
    Serial.println("Starting daily weather request...");

    const uint32_t started = millis();
    const int result = weather.getDaily(data, count);

    Serial.printf(
        "Daily weather request returned after %lu ms\n",
        static_cast<unsigned long>(millis() - started));

    if (result != 0) {
        Serial.printf(
            "Daily weather request failed (%d): %s\n",
            result,
            weather.lastErrorMessage());
        return false;
    }

    if (data[0].date[0] == '\0') {
        Serial.println("Daily weather request returned no data");
        return false;
    }

    return true;
}

inline bool updateWeatherData(open_meteoapi& weather, OpenMeteoCurrentData& data, uint32_t& nextFetchAt, uint32_t fetchIntervalMs, uint32_t retryIntervalMs) {
    if (!isDue(nextFetchAt)) {
        return false;
    }

    const bool succeeded = GetCurrentWeather(weather, data);

    scheduleNextFetch(
        nextFetchAt,
        fetchIntervalMs,
        succeeded,
        retryIntervalMs);

    return succeeded;
}

inline bool updateWeatherData(open_meteoapi& weather, OpenMeteoHourlyData* data, uint8_t count, uint32_t& nextFetchAt, uint32_t fetchIntervalMs, uint32_t retryIntervalMs) {
    if (!isDue(nextFetchAt)) {
        return false;
    }

    const bool succeeded = GetHourlyWeather(weather, data, count);

    scheduleNextFetch(
        nextFetchAt,
        fetchIntervalMs,
        succeeded,
        retryIntervalMs);

    return succeeded;
}

inline bool updateWeatherData(open_meteoapi& weather, OpenMeteoDailyData* data, uint8_t count, uint32_t& nextFetchAt, uint32_t fetchIntervalMs, uint32_t retryIntervalMs) {
    if (!isDue(nextFetchAt)) {
        return false;
    }

    const bool succeeded = GetDailyWeather(weather, data, count);

    scheduleNextFetch(
        nextFetchAt,
        fetchIntervalMs,
        succeeded,
        retryIntervalMs);

    return succeeded;
}

inline void updateWeatherData(bool current = false,bool hourly = true,bool daily = true) {

    using namespace OpenMeteoAppConfig;

    if (current && isDue(nextCurrentFetchAt)) {
        hasCurrentWeatherData = false;
        EnabledCurrentWeatherData = true;
        if (updateWeatherData(
            weather,
            currentData,
            nextCurrentFetchAt,
            CURRENT_FETCH_INTERVAL_MS,
            REQUEST_RETRY_INTERVAL_MS)) {
            hasCurrentWeatherData = true;
            MeteoPrint::printCurrent(currentData);
        }
    }

    if (hourly && isDue(nextHourlyFetchAt)) {
        hasHourlyWeatherData = false;
        EnabledHourlyWeatherData = true;
        if (updateWeatherData(
            weather,
            hourlyData,
            HOURLY_GET_COUNT,
            nextHourlyFetchAt,
            HOURLY_FETCH_INTERVAL_MS,
            REQUEST_RETRY_INTERVAL_MS)) {
            hasHourlyWeatherData = true;
            MeteoPrint::printHourly(hourlyData, HOURLY_GET_COUNT);
        }
    }

    if (daily && isDue(nextDailyFetchAt)) {
        hasDailyWeatherData = false;
        EnabledDailyWeatherData = true;
        if (updateWeatherData(
            weather,
            dailyData,
            DAILY_GET_COUNT,
            nextDailyFetchAt,
            DAILY_FETCH_INTERVAL_MS,
            REQUEST_RETRY_INTERVAL_MS)) {
            hasDailyWeatherData = true;
            MeteoPrint::printDaily(dailyData, DAILY_GET_COUNT);
        }
    }
}

#endif