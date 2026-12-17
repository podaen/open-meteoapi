/*
 Name:		open_meteoapi_get.h
 Description: Convenience functions for retrieving Open-Meteo weather data.
*/
//
#pragma once
#ifndef OPEN_METEOAPI_GET_H
#define OPEN_METEOAPI_GET_H

#if defined(ARDUINO) && ARDUINO >= 100
#include "Arduino.h"
#else
#include "WProgram.h"
#endif
#ifdef CUSTOMCONFIG
#include "open_meteoapi_custom_config.h"
#else
#include <open_meteoapi_config.h>
#endif // CUSTOMCONFIG
#include "open_meteoapi.h"
#include <stdint.h>
#include <stddef.h>
#include <time.h>

struct LocalDateTimeData {
    int year = 0;
    uint8_t month = 0;
    uint8_t day = 0;
    uint8_t hour = 0;
    uint8_t minute = 0;
    uint8_t second = 0;
    uint8_t weekday = 0;
    char date[11] = {};
};
class LocalDateTime {
public:
    void configureTimeSync(const char* ntpServer, const char* timeZoneInfo, uint32_t syncIntervalMs);

    void updateTimeSync();

    void updateTimeSync(const char* ntpServer, const char* timeZoneInfo, uint32_t syncIntervalMs);

    bool isTimeSynchronized() const;

    bool getLocalTime(struct tm& timeInfo,uint32_t timeoutMs) const;

    bool getLocalDateTime(LocalDateTimeData& dateTime,uint32_t timeoutMs) const;

    bool formatLocalTime(char* buffer, size_t bufferSize, uint32_t timeoutMs) const;


private:
    bool isDue(uint32_t nextTimeSyncAt) const;

    const char* _ntpServer = nullptr;
    const char* _timeZoneInfo = nullptr;
    uint32_t _timeSyncIntervalMs = 0;

    bool _timeSynchronized = false;
    uint32_t _nextTimeSyncAt = 0;
};
class OpenMeteoGet {
public:
    void setNextFetchTimes(uint32_t currentFetchAt, uint32_t hourlyFetchAt, uint32_t dailyFetchAt);

    void setNextCurrentFetchAt(uint32_t fetchAt);

    void setNextHourlyFetchAt(uint32_t fetchAt);

    void setNextDailyFetchAt(uint32_t fetchAt);

    bool isDue(uint32_t nextFetchAt) const;

    explicit OpenMeteoGet(open_meteoapi& weather);

    bool getCurrentWeather(OpenMeteoCurrentData& data);
    bool getHourlyWeather(OpenMeteoHourlyData* data, uint8_t count);
    bool getDailyWeather(OpenMeteoDailyData* data, uint8_t count);

    bool updateWeatherData(
        OpenMeteoCurrentData& data,
        uint32_t& nextFetchAt,
        uint32_t fetchIntervalMs,
        uint32_t retryIntervalMs);

    bool updateWeatherData(
        OpenMeteoHourlyData* data,
        uint8_t count,
        uint32_t& nextFetchAt,
        uint32_t fetchIntervalMs,
        uint32_t retryIntervalMs);

    bool updateWeatherData(
        OpenMeteoDailyData* data,
        uint8_t count,
        uint32_t& nextFetchAt,
        uint32_t fetchIntervalMs,
        uint32_t retryIntervalMs);

    void updateCurrentWeather();
    void updateHourlyWeather();
    void updateDailyWeather();

    void updateAllWeatherData(bool current = false, bool hourly = true, bool daily = true);

    bool hasCurrentWeatherData() const;
    bool hasHourlyWeatherData() const;
    bool hasDailyWeatherData() const;

    const OpenMeteoCurrentData& currentData() const;
    const OpenMeteoHourlyData* hourlyData() const;
    const OpenMeteoDailyData* dailyData() const;

private:
    open_meteoapi& _weather;

    void scheduleNextFetch(
        uint32_t& nextFetchAt,
        uint32_t fetchIntervalMs,
        bool requestSucceeded,
        uint32_t retryIntervalMs);

    OpenMeteoCurrentData _currentData;
    OpenMeteoHourlyData _hourlyData[OpenMeteoConfig::HOURLY_GET_COUNT];
    OpenMeteoDailyData _dailyData[OpenMeteoConfig::DAILY_GET_COUNT];

    uint32_t _nextCurrentFetchAt = 0;
    uint32_t _nextHourlyFetchAt = 0;
    uint32_t _nextDailyFetchAt = 0;

    bool _hasCurrentWeatherData = false;
    bool _hasHourlyWeatherData = false;
    bool _hasDailyWeatherData = false;
};
#endif