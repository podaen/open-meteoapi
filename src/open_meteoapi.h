/*
 Name:		open_meteoapi.h
 Created:	10/22/2026 9:29:21 PM
 Author:	Daen
 Documentation: https://open-meteo.com/en/docs
*/
//
#pragma once
#ifndef _open_meteoapi_h
#define _open_meteoapi_h

#if defined(ARDUINO) && ARDUINO >= 100
	#include "Arduino.h"
#else
	#include "WProgram.h"
#endif


#include <JsonListener.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include "open_meteoapi_config.h"

class OpenMeteoJsonListener;

static const uint8_t OPEN_METEO_MAX_DAILY = 16;
static const uint8_t OPEN_METEO_MAX_HOURLY = 48;

//struct OpenMeteoDailyData {
//	char date[11] = {};
//	float temperatureMin = NAN;
//	float temperatureMax = NAN;
//	char sunrise[20] = {};
//	char sunset[20] = {};
//	float rainSum = NAN;
//	float snowfallSum = NAN;
//	float windGustsMax = NAN;
//	float windSpeedMax = NAN;
//	float moonPhase = NAN;
//	float windDirectionDominant = NAN;
//	float apparentTemperatureMax = NAN;
//	float apparentTemperatureMin = NAN;
//	char moonrise[20] = {};
//	int weatherCode = -1;
//};
struct OpenMeteoDailyData {
	char date[11] = {};
	float temperatureMin = NAN;
	float temperatureMax = NAN;
	char sunrise[20] = {};
	char sunset[20] = {};
	float daylightDuration = NAN;
	float sunshineDuration = NAN;
	float rainSum = NAN;
	float snowfallSum = NAN;
	float precipitationSum = NAN;
	float showersSum = NAN;
	float precipitationHours = NAN;
	float precipitationProbabilityMax = NAN;
	float precipitationProbabilityMean = NAN;
	float shortwaveRadiationSum = NAN;
	float et0FaoEvapotranspiration = NAN;
	float uvIndexMax = NAN;
	float uvIndexClearSkyMax = NAN;
	float windGustsMax = NAN;
	float windSpeedMax = NAN;
	float moonPhase = NAN;
	float windDirectionDominant = NAN;
	float apparentTemperatureMax = NAN;
	float apparentTemperatureMin = NAN;
	char moonrise[20] = {};
	char moonset[20] = {};
	int weatherCode = -1;
};

//struct OpenMeteoHourlyData {
//    char time[20] = {};
//    float temperature = NAN;
//    int weatherCode = -1;
//    float rain = NAN;
//    float snowfall = NAN;
//    float relativeHumidity = NAN;
//    float windSpeed = NAN;
//};
struct OpenMeteoHourlyData {
	char time[20] = {};
	float temperature = NAN;
	int weatherCode = -1;
	float rain = NAN;
	float snowfall = NAN;
	float relativeHumidity = NAN;
	float dewPoint = NAN;
	float apparentTemperature = NAN;
	float precipitationProbability = NAN;
	float precipitation = NAN;
	float showers = NAN;
	float snowDepth = NAN;
	float pressureMsl = NAN;
	float surfacePressure = NAN;
	float cloudCover = NAN;
	float cloudCoverLow = NAN;
	float cloudCoverMid = NAN;
	float cloudCoverHigh = NAN;
	float visibility = NAN;
	float evapotranspiration = NAN;
	float et0FaoEvapotranspiration = NAN;
	float vapourPressureDeficit = NAN;
	float windSpeed = NAN;
	float windSpeed80m = NAN;
	float windSpeed120m = NAN;
	float windSpeed180m = NAN;
	float windDirection = NAN;
	float windDirection80m = NAN;
	float windDirection120m = NAN;
	float windDirection180m = NAN;
	float windGusts = NAN;
	int isDay = -1;
	float shortwaveRadiation = NAN;
	float directRadiation = NAN;
	float diffuseRadiation = NAN;
	float directNormalIrradiance = NAN;
	float globalTiltedIrradiance = NAN;
	float terrestrialRadiation = NAN;
	float uvIndex = NAN;
	float uvIndexClearSky = NAN;
	float soilTemperature0cm = NAN;
	float soilTemperature6cm = NAN;
	float soilTemperature18cm = NAN;
	float soilTemperature54cm = NAN;
	float soilMoisture0To1cm = NAN;
	float soilMoisture1To3cm = NAN;
	float soilMoisture3To9cm = NAN;
	float soilMoisture9To27cm = NAN;
	float soilMoisture27To81cm = NAN;
};

//struct OpenMeteoCurrentData {
//	char time[20] = {};
//	float temperature = NAN;
//	int weatherCode = -1;
//	float rain = NAN;
//	float snowfall = NAN;
//	float relativeHumidity = NAN;
//};
struct OpenMeteoCurrentData {
	char time[20] = {};
	float temperature = NAN;
	int weatherCode = -1;
	float rain = NAN;
	float snowfall = NAN;
	float relativeHumidity = NAN;
	float apparentTemperature = NAN;
	int isDay = -1;
	float precipitation = NAN;
	float showers = NAN;
	float snowDepth = NAN;
	float cloudCover = NAN;
	float pressureMsl = NAN;
	float surfacePressure = NAN;
	float windSpeed = NAN;
	float windDirection = NAN;
	float windGusts = NAN;
};

class open_meteoapi {
public:
    open_meteoapi();

    uint32_t interval = 0;

    void begin(WiFiClientSecure& client);

    void begin(
        WiFiClientSecure& client,
        float latitude,
        float longitude,
        const char* timezone = OpenMeteoConfig::TIMEZONE);

    void setCACert(const char* rootCA);
    void setTemperatureUnit(const char* unit);
    void setWindSpeedUnit(const char* unit);
    void setPrecipitationUnit(const char* unit);
    void setForecastDays(uint8_t days);

    int getDaily(OpenMeteoDailyData* out, uint8_t count);
    int getHourly(OpenMeteoHourlyData* out, uint8_t count);
    int getCurrent(OpenMeteoCurrentData* out);

    void setTimeout(uint16_t milliseconds);
    int lastError() const { return _lastError; }
    const char* lastErrorMessage() const;

private:
    WiFiClientSecure* _client;
    const char* _caCert;
    float _latitude;
    float _longitude;
    char _timezone[48];
    char _temperatureUnit[16];
    char _windSpeedUnit[8];
    char _precipitationUnit[16];
    uint8_t _forecastDays;
    uint16_t _timeout;
    uint32_t _lastRequest;
    char _lastRequestSection[12];
    int _lastError;
    char _transportError[96];

    int request(
        const char* section,
        const char* variables,
        uint8_t count,
        OpenMeteoJsonListener& listener);

    String makeUrl(
        const char* section,
        const char* variables,
        uint8_t count);

    static String encode(const char* value);
};

#endif

