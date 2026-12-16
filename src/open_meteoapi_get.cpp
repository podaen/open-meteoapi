/*
 Name:		open_meteoapi_get.cpp
 Created:	10/22/2026 9:29:21 PM
 Author:	Daen
 Documentation: https://open-meteo.com/en/docs
*/
#include "open_meteoapi_get.h"

#include <WiFi.h>
#include <time.h>
#include <esp_sntp.h>
#include <stdio.h>

#ifdef CUSTOMCONFIG
#include "open_meteoapi_custom_config.h"
#else
#include <open_meteoapi_config.h>
#endif // CUSTOMCONFIG

#include <open_meteoapi_print.h>

bool LocalDateTime::isDue(uint32_t nextTimeSyncAt) const {
    if (nextTimeSyncAt == 0) {
        return true;
    }

    return static_cast<int32_t>(millis() - nextTimeSyncAt) >= 0;
}

void LocalDateTime::updateTimeSync(const char* ntpServer, const char* timeZoneInfo, uint32_t syncIntervalMs) {

    if (!_timeSynchronized &&
        sntp_get_sync_status() == SNTP_SYNC_STATUS_COMPLETED) {

        _timeSynchronized = true;

        Serial.println("Time synchronized");
        Serial.println();
    }

    if (WiFi.status() != WL_CONNECTED ||
        !isDue(_nextTimeSyncAt)) {
        return;
    }

    Serial.println("Synchronizing time with NTP server...");
    configTzTime(timeZoneInfo, ntpServer);

    _nextTimeSyncAt = millis() + syncIntervalMs;
}

bool LocalDateTime::isTimeSynchronized() const {
    return _timeSynchronized;
}

void LocalDateTime::configureTimeSync(const char* ntpServer, const char* timeZoneInfo, uint32_t syncIntervalMs) {
    _ntpServer = ntpServer;
    _timeZoneInfo = timeZoneInfo;
    _timeSyncIntervalMs = syncIntervalMs;
}

void LocalDateTime::updateTimeSync() {
    if (_ntpServer == nullptr ||
        _timeZoneInfo == nullptr ||
        _timeSyncIntervalMs == 0) {
        return;
    }

    updateTimeSync(
        _ntpServer,
        _timeZoneInfo,
        _timeSyncIntervalMs);
}

bool LocalDateTime::getLocalTime(struct tm& timeInfo, uint32_t timeoutMs) const {
    if (!isTimeSynchronized()) {
        return false;
    }

    return ::getLocalTime(&timeInfo, timeoutMs);
}

bool LocalDateTime::getLocalDateTime(LocalDateTimeData& dateTime, uint32_t timeoutMs) const {
    struct tm timeInfo;

    if (!getLocalTime(timeInfo, timeoutMs)) {
        return false;
    }

    dateTime.year = timeInfo.tm_year + 1900;
    dateTime.month = static_cast<uint8_t>(timeInfo.tm_mon + 1);
    dateTime.day = static_cast<uint8_t>(timeInfo.tm_mday);
    dateTime.hour = static_cast<uint8_t>(timeInfo.tm_hour);
    dateTime.minute = static_cast<uint8_t>(timeInfo.tm_min);
    dateTime.second = static_cast<uint8_t>(timeInfo.tm_sec);
    dateTime.weekday = static_cast<uint8_t>(timeInfo.tm_wday);

    if (strftime(
        dateTime.date,
        sizeof(dateTime.date),
        "%Y-%m-%d",
        &timeInfo) == 0) {
        dateTime.date[0] = '\0';
        return false;
    }

    return true;
}

bool LocalDateTime::formatLocalTime(char* buffer, size_t bufferSize, uint32_t timeoutMs) const {
    if (buffer == nullptr || bufferSize == 0) {
        return false;
    }

    struct tm timeInfo;

    if (!getLocalTime(timeInfo, timeoutMs)) {
        buffer[0] = '\0';
        return false;
    }

    char dateText[24];

    if (strftime(
        dateText,
        sizeof(dateText),
        "%Y-%m-%d %H:%M:%S",
        &timeInfo) == 0) {
        buffer[0] = '\0';
        return false;
    }

    if (timeInfo.tm_wday < 0 || timeInfo.tm_wday > 6) {
        buffer[0] = '\0';
        return false;
    }

    const int written = snprintf(
        buffer,
        bufferSize,
        "%s, %s",
        OpenMeteoAppConfig::DAYS_OF_THE_WEEK[timeInfo.tm_wday],
        dateText);

    return written > 0 &&
        static_cast<size_t>(written) < bufferSize;
}


void OpenMeteoGet::setNextFetchTimes(uint32_t currentFetchAt,uint32_t hourlyFetchAt,uint32_t dailyFetchAt) {
    _nextCurrentFetchAt = currentFetchAt;
    _nextHourlyFetchAt = hourlyFetchAt;
    _nextDailyFetchAt = dailyFetchAt;
}

void OpenMeteoGet::setNextCurrentFetchAt(uint32_t fetchAt) {
    _nextCurrentFetchAt = fetchAt;
}

void OpenMeteoGet::setNextHourlyFetchAt(uint32_t fetchAt) {
    _nextHourlyFetchAt = fetchAt;
}

void OpenMeteoGet::setNextDailyFetchAt(uint32_t fetchAt) {
    _nextDailyFetchAt = fetchAt;
}

void OpenMeteoGet::scheduleNextFetch(uint32_t& nextFetchAt,uint32_t fetchIntervalMs,bool requestSucceeded,uint32_t retryIntervalMs) {

    const uint32_t interval =
        requestSucceeded ? fetchIntervalMs : retryIntervalMs;

    nextFetchAt = millis() + interval;
}


bool OpenMeteoGet::isDue(uint32_t nextFetchAt) const {
    if (nextFetchAt == 0) {
        return true;
    }

    return static_cast<int32_t>(millis() - nextFetchAt) >= 0;
}

OpenMeteoGet::OpenMeteoGet(open_meteoapi& weather)
    : _weather(weather) {
}

bool OpenMeteoGet::getCurrentWeather(OpenMeteoCurrentData& data) {
    Serial.println();
    Serial.println("Starting current weather request...");

    const uint32_t started = millis();
    const int result = _weather.getCurrent(&data);

    Serial.printf(
        "Current weather request returned after %lu ms\n",
        static_cast<unsigned long>(millis() - started));

    if (result != 0) {
        Serial.printf(
            "Current weather request failed (%d): %s\n",
            result,
            _weather.lastErrorMessage());

        return false;
    }

    if (data.time[0] == '\0') {
        Serial.println("Current weather request returned no data");
        return false;
    }

    return true;
}

bool OpenMeteoGet::getHourlyWeather(OpenMeteoHourlyData* data,uint8_t count) {

    if (data == nullptr || count == 0) {
        Serial.println("Hourly weather request has invalid output data");
        return false;
    }

    Serial.println();
    Serial.println("Starting hourly weather request...");

    const uint32_t started = millis();
    const int result = _weather.getHourly(data, count);

    Serial.printf(
        "Hourly weather request returned after %lu ms\n",
        static_cast<unsigned long>(millis() - started));

    if (result != 0) {
        Serial.printf(
            "Hourly weather request failed (%d): %s\n",
            result,
            _weather.lastErrorMessage());

        return false;
    }

    if (data[0].time[0] == '\0') {
        Serial.println("Hourly weather request returned no data");
        return false;
    }

    return true;
}

bool OpenMeteoGet::getDailyWeather(OpenMeteoDailyData* data,uint8_t count) {

    if (data == nullptr || count == 0) {
        Serial.println("Daily weather request has invalid output data");
        return false;
    }

    Serial.println();
    Serial.println("Starting daily weather request...");

    const uint32_t started = millis();
    const int result = _weather.getDaily(data, count);

    Serial.printf(
        "Daily weather request returned after %lu ms\n",
        static_cast<unsigned long>(millis() - started));

    if (result != 0) {
        Serial.printf(
            "Daily weather request failed (%d): %s\n",
            result,
            _weather.lastErrorMessage());

        return false;
    }

    if (data[0].date[0] == '\0') {
        Serial.println("Daily weather request returned no data");
        return false;
    }

    return true;
}

bool OpenMeteoGet::updateWeatherData(OpenMeteoCurrentData& data, uint32_t& nextFetchAt, uint32_t fetchIntervalMs, uint32_t retryIntervalMs) {

    if (!isDue(nextFetchAt)) {
        return false;
    }

    const bool succeeded = getCurrentWeather(data);

    scheduleNextFetch(
        nextFetchAt,
        fetchIntervalMs,
        succeeded,
        retryIntervalMs);

    return succeeded;
}

bool OpenMeteoGet::updateWeatherData(OpenMeteoHourlyData* data,uint8_t count,uint32_t& nextFetchAt,uint32_t fetchIntervalMs,uint32_t retryIntervalMs) {

    if (!isDue(nextFetchAt)) {
        return false;
    }

    const bool succeeded = getHourlyWeather(data, count);

    scheduleNextFetch(
        nextFetchAt,
        fetchIntervalMs,
        succeeded,
        retryIntervalMs);

    return succeeded;
}

bool OpenMeteoGet::updateWeatherData(OpenMeteoDailyData* data,uint8_t count,uint32_t& nextFetchAt,uint32_t fetchIntervalMs,uint32_t retryIntervalMs) {

    if (!isDue(nextFetchAt)) {
        return false;
    }

    const bool succeeded = getDailyWeather(data, count);

    scheduleNextFetch(
        nextFetchAt,
        fetchIntervalMs,
        succeeded,
        retryIntervalMs);

    return succeeded;
}

void OpenMeteoGet::updateCurrentWeather() {
    if (!isDue(_nextCurrentFetchAt)) {
        return;
    }

    _hasCurrentWeatherData = false;

    const bool succeeded = updateWeatherData(
        _currentData,
        _nextCurrentFetchAt,
        OpenMeteoAppConfig::CURRENT_FETCH_INTERVAL_MS,
        OpenMeteoAppConfig::REQUEST_RETRY_INTERVAL_MS);

    if (succeeded) {
        _hasCurrentWeatherData = true;

        MeteoPrint::printCurrent(
            Serial,
            _currentData);
    }
}

void OpenMeteoGet::updateHourlyWeather() {
    if (!isDue(_nextHourlyFetchAt)) {
        return;
    }

    _hasHourlyWeatherData = false;

    const bool succeeded = updateWeatherData(
        _hourlyData,
        OpenMeteoAppConfig::HOURLY_GET_COUNT,
        _nextHourlyFetchAt,
        OpenMeteoAppConfig::HOURLY_FETCH_INTERVAL_MS,
        OpenMeteoAppConfig::REQUEST_RETRY_INTERVAL_MS);

    if (succeeded) {
        _hasHourlyWeatherData = true;

        MeteoPrint::printHourly(
            Serial,
            _hourlyData,
            OpenMeteoAppConfig::HOURLY_GET_COUNT);
    }
}

void OpenMeteoGet::updateDailyWeather() {
    if (!isDue(_nextDailyFetchAt)) {
        return;
    }

    _hasDailyWeatherData = false;

    const bool succeeded = updateWeatherData(
        _dailyData,
        OpenMeteoAppConfig::DAILY_GET_COUNT,
        _nextDailyFetchAt,
        OpenMeteoAppConfig::DAILY_FETCH_INTERVAL_MS,
        OpenMeteoAppConfig::REQUEST_RETRY_INTERVAL_MS);

    if (succeeded) {
        _hasDailyWeatherData = true;

        MeteoPrint::printDaily(
            Serial,
            _dailyData,
            OpenMeteoAppConfig::DAILY_GET_COUNT);
    }
}

void OpenMeteoGet::updateAllWeatherData(bool current, bool hourly, bool daily) {
    if (current && isDue(_nextCurrentFetchAt)) {
        _hasCurrentWeatherData = updateWeatherData(
            _currentData,
            _nextCurrentFetchAt,
            OpenMeteoAppConfig::CURRENT_FETCH_INTERVAL_MS,
            OpenMeteoAppConfig::REQUEST_RETRY_INTERVAL_MS);
    }

    if (hourly && isDue(_nextHourlyFetchAt)) {
        _hasHourlyWeatherData = updateWeatherData(
            _hourlyData,
            OpenMeteoAppConfig::HOURLY_GET_COUNT,
            _nextHourlyFetchAt,
            OpenMeteoAppConfig::HOURLY_FETCH_INTERVAL_MS,
            OpenMeteoAppConfig::REQUEST_RETRY_INTERVAL_MS);
    }

    if (daily && isDue(_nextDailyFetchAt)) {
        _hasDailyWeatherData = updateWeatherData(
            _dailyData,
            OpenMeteoAppConfig::DAILY_GET_COUNT,
            _nextDailyFetchAt,
            OpenMeteoAppConfig::DAILY_FETCH_INTERVAL_MS,
            OpenMeteoAppConfig::REQUEST_RETRY_INTERVAL_MS);
    }
}

bool OpenMeteoGet::hasCurrentWeatherData() const {
    return _hasCurrentWeatherData;
}

bool OpenMeteoGet::hasDailyWeatherData() const {
    return _hasDailyWeatherData;
}

bool OpenMeteoGet::hasHourlyWeatherData() const {
    return _hasHourlyWeatherData;
}

const OpenMeteoCurrentData& OpenMeteoGet::currentData() const {
    return _currentData;
}

const OpenMeteoHourlyData* OpenMeteoGet::hourlyData() const {
    return _hourlyData;
}

const OpenMeteoDailyData* OpenMeteoGet::dailyData() const {
    return _dailyData;
}