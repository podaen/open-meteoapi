#pragma once

#include <Arduino.h>
#include <time.h>

#include <open_meteoapi.h>

namespace MeteoPrint {

    inline void printTime( Print& output,const char* const* daysOfTheWeek,const char* const* months) {
        struct tm timeInfo = {};

        if (!getLocalTime(&timeInfo, 0)) {
            return;
        }

        if (timeInfo.tm_wday < 0 ||
            timeInfo.tm_wday >= 7 ||
            timeInfo.tm_mon < 0 ||
            timeInfo.tm_mon >= 12) {
            return;
        }

        char timeText[16];

        strftime(timeText, sizeof(timeText), "%H:%M:%S", &timeInfo);

        output.print("Time: ");
        output.print(timeText);
        output.print(" | Day: ");
        output.print(daysOfTheWeek[timeInfo.tm_wday]);
        output.print(" | Date: ");
        output.print(timeInfo.tm_mday);
        output.print(" ");
        output.print(months[timeInfo.tm_mon]);
        output.print(" ");
        output.println(timeInfo.tm_year + 1900);
    }

    inline void printIfEnabled(
        Print& output,
        const OpenMeteoConfig::VariableOption* fields,
        uint8_t index,
        const char* label,
        const char* value) {

        if (fields[index].enabled) {
            output.print(label);
            output.print(value);
            output.print(" | ");
        }
    }

    inline void printIfEnabled(
        Print& output,
        const OpenMeteoConfig::VariableOption* fields,
        uint8_t index,
        const char* label,
        float value,
        uint8_t digits) {

        if (fields[index].enabled) {
            output.print(label);
            output.print(value, digits);
            output.print(" | ");
        }
    }

    inline void printIfEnabled(
        Print& output,
        const OpenMeteoConfig::VariableOption* fields,
        uint8_t index,
        const char* label,
        int value) {

        if (fields[index].enabled) {
            output.print(label);
            output.print(value);
            output.print(" | ");
        }
    }

    inline void printCurrent(Print& output, const OpenMeteoCurrentData& data) {
        output.println("--- Current weather ---");

        printIfEnabled(output, OpenMeteoConfig::CURRENT_FIELDS, 0, "Temperature: ", data.temperature, 1);
        printIfEnabled(output, OpenMeteoConfig::CURRENT_FIELDS, 1, "Relative humidity: ", data.relativeHumidity, 0);
        printIfEnabled(output, OpenMeteoConfig::CURRENT_FIELDS, 2, "Apparent temperature: ", data.apparentTemperature, 1);
        printIfEnabled(output, OpenMeteoConfig::CURRENT_FIELDS, 3, "Is day: ", data.isDay);
        printIfEnabled(output, OpenMeteoConfig::CURRENT_FIELDS, 4, "Precipitation: ", data.precipitation, 1);
        printIfEnabled(output, OpenMeteoConfig::CURRENT_FIELDS, 5, "Rain: ", data.rain, 1);
        printIfEnabled(output, OpenMeteoConfig::CURRENT_FIELDS, 6, "Showers: ", data.showers, 1);
        printIfEnabled(output, OpenMeteoConfig::CURRENT_FIELDS, 7, "Snowfall: ", data.snowfall, 1);
        printIfEnabled(output, OpenMeteoConfig::CURRENT_FIELDS, 8, "Snow depth: ", data.snowDepth, 1);
        printIfEnabled(output, OpenMeteoConfig::CURRENT_FIELDS, 9, "Weather code: ", data.weatherCode);
        printIfEnabled(output, OpenMeteoConfig::CURRENT_FIELDS, 10, "Cloud cover: ", data.cloudCover, 1);
        printIfEnabled(output, OpenMeteoConfig::CURRENT_FIELDS, 11, "Pressure MSL: ", data.pressureMsl, 1);
        printIfEnabled(output, OpenMeteoConfig::CURRENT_FIELDS, 12, "Surface pressure: ", data.surfacePressure, 1);
        printIfEnabled(output, OpenMeteoConfig::CURRENT_FIELDS, 13, "Wind speed: ", data.windSpeed, 1);
        printIfEnabled(output, OpenMeteoConfig::CURRENT_FIELDS, 14, "Wind direction: ", data.windDirection, 1);
        printIfEnabled(output, OpenMeteoConfig::CURRENT_FIELDS, 15, "Wind gusts: ", data.windGusts, 1);

        output.println();
    }

    inline void printHourly(Print& output, const OpenMeteoHourlyData* data, uint8_t count) {
        output.println("--- Hourly forecast ---");

        for (uint8_t i = 0; i < count; ++i) {
            output.print("Time: ");
            output.println(data[i].time);

            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 0, "Temperature: ", data[i].temperature, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 1, "Relative humidity: ", data[i].relativeHumidity, 0);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 2, "Dew point: ", data[i].dewPoint, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 3, "Apparent temperature: ", data[i].apparentTemperature, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 4, "Precipitation probability: ", data[i].precipitationProbability, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 5, "Precipitation: ", data[i].precipitation, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 6, "Rain: ", data[i].rain, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 7, "Showers: ", data[i].showers, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 8, "Snowfall: ", data[i].snowfall, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 9, "Snow depth: ", data[i].snowDepth, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 10, "Weather code: ", data[i].weatherCode);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 11, "Pressure MSL: ", data[i].pressureMsl, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 12, "Surface pressure: ", data[i].surfacePressure, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 13, "Cloud cover: ", data[i].cloudCover, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 14, "Cloud cover low: ", data[i].cloudCoverLow, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 15, "Cloud cover mid: ", data[i].cloudCoverMid, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 16, "Cloud cover high: ", data[i].cloudCoverHigh, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 17, "Visibility: ", data[i].visibility, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 18, "Evapotranspiration: ", data[i].evapotranspiration, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 19, "ET0 FAO evapotranspiration: ", data[i].et0FaoEvapotranspiration, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 20, "Vapour pressure deficit: ", data[i].vapourPressureDeficit, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 21, "Wind speed: ", data[i].windSpeed, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 22, "Wind speed at 80 m: ", data[i].windSpeed80m, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 23, "Wind speed at 120 m: ", data[i].windSpeed120m, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 24, "Wind speed at 180 m: ", data[i].windSpeed180m, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 25, "Wind direction: ", data[i].windDirection, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 26, "Wind direction at 80 m: ", data[i].windDirection80m, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 27, "Wind direction at 120 m: ", data[i].windDirection120m, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 28, "Wind direction at 180 m: ", data[i].windDirection180m, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 29, "Wind gusts: ", data[i].windGusts, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 30, "Is day: ", data[i].isDay);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 31, "Shortwave radiation: ", data[i].shortwaveRadiation, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 32, "Direct radiation: ", data[i].directRadiation, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 33, "Diffuse radiation: ", data[i].diffuseRadiation, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 34, "Direct normal irradiance: ", data[i].directNormalIrradiance, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 35, "Global tilted irradiance: ", data[i].globalTiltedIrradiance, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 36, "Terrestrial radiation: ", data[i].terrestrialRadiation, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 37, "UV index: ", data[i].uvIndex, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 38, "UV index clear sky: ", data[i].uvIndexClearSky, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 39, "Soil temperature 0 cm: ", data[i].soilTemperature0cm, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 40, "Soil temperature 6 cm: ", data[i].soilTemperature6cm, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 41, "Soil temperature 18 cm: ", data[i].soilTemperature18cm, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 42, "Soil temperature 54 cm: ", data[i].soilTemperature54cm, 1);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 43, "Soil moisture 0-1 cm: ", data[i].soilMoisture0To1cm, 3);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 44, "Soil moisture 1-3 cm: ", data[i].soilMoisture1To3cm, 3);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 45, "Soil moisture 3-9 cm: ", data[i].soilMoisture3To9cm, 3);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 46, "Soil moisture 9-27 cm: ", data[i].soilMoisture9To27cm, 3);
            printIfEnabled(output, OpenMeteoConfig::HOURLY_FIELDS, 47, "Soil moisture 27-81 cm: ", data[i].soilMoisture27To81cm, 3);

            output.println();
        }
    }

    inline void printDaily(Print& output, const OpenMeteoDailyData* data, uint8_t count) {
        output.println("--- Daily forecast ---");

        for (uint8_t i = 0; i < count; ++i) {
            output.print("Date: ");
            output.println(data[i].date);

            printIfEnabled(output, OpenMeteoConfig::DAILY_FIELDS, 0, "Weather code: ", data[i].weatherCode);
            printIfEnabled(output, OpenMeteoConfig::DAILY_FIELDS, 1, "Temperature maximum: ", data[i].temperatureMax, 1);
            printIfEnabled(output, OpenMeteoConfig::DAILY_FIELDS, 2, "Temperature minimum: ", data[i].temperatureMin, 1);
            printIfEnabled(output, OpenMeteoConfig::DAILY_FIELDS, 3, "Apparent temperature maximum: ", data[i].apparentTemperatureMax, 1);
            printIfEnabled(output, OpenMeteoConfig::DAILY_FIELDS, 4, "Apparent temperature minimum: ", data[i].apparentTemperatureMin, 1);
            printIfEnabled(output, OpenMeteoConfig::DAILY_FIELDS, 5, "Sunrise: ", data[i].sunrise);
            printIfEnabled(output, OpenMeteoConfig::DAILY_FIELDS, 6, "Sunset: ", data[i].sunset);
            printIfEnabled(output, OpenMeteoConfig::DAILY_FIELDS, 7, "Daylight duration: ", data[i].daylightDuration, 1);
            printIfEnabled(output, OpenMeteoConfig::DAILY_FIELDS, 8, "Sunshine duration: ", data[i].sunshineDuration, 1);
            printIfEnabled(output, OpenMeteoConfig::DAILY_FIELDS, 9, "Precipitation sum: ", data[i].precipitationSum, 1);
            printIfEnabled(output, OpenMeteoConfig::DAILY_FIELDS, 10, "Rain sum: ", data[i].rainSum, 1);
            printIfEnabled(output, OpenMeteoConfig::DAILY_FIELDS, 11, "Showers sum: ", data[i].showersSum, 1);
            printIfEnabled(output, OpenMeteoConfig::DAILY_FIELDS, 12, "Snowfall sum: ", data[i].snowfallSum, 1);
            printIfEnabled(output, OpenMeteoConfig::DAILY_FIELDS, 13, "Precipitation hours: ", data[i].precipitationHours, 1);
            printIfEnabled(output, OpenMeteoConfig::DAILY_FIELDS, 14, "Precipitation probability maximum: ", data[i].precipitationProbabilityMax, 1);
            printIfEnabled(output, OpenMeteoConfig::DAILY_FIELDS, 15, "Precipitation probability mean: ", data[i].precipitationProbabilityMean, 1);
            printIfEnabled(output, OpenMeteoConfig::DAILY_FIELDS, 16, "Shortwave radiation sum: ", data[i].shortwaveRadiationSum, 1);
            printIfEnabled(output, OpenMeteoConfig::DAILY_FIELDS, 17, "ET0 FAO evapotranspiration: ", data[i].et0FaoEvapotranspiration, 1);
            printIfEnabled(output, OpenMeteoConfig::DAILY_FIELDS, 18, "UV index maximum: ", data[i].uvIndexMax, 1);
            printIfEnabled(output, OpenMeteoConfig::DAILY_FIELDS, 19, "UV index clear sky maximum: ", data[i].uvIndexClearSkyMax, 1);
            printIfEnabled(output, OpenMeteoConfig::DAILY_FIELDS, 20, "Wind speed maximum: ", data[i].windSpeedMax, 1);
            printIfEnabled(output, OpenMeteoConfig::DAILY_FIELDS, 21, "Wind gusts maximum: ", data[i].windGustsMax, 1);
            printIfEnabled(output, OpenMeteoConfig::DAILY_FIELDS, 22, "Wind direction dominant: ", data[i].windDirectionDominant, 1);
            printIfEnabled(output, OpenMeteoConfig::DAILY_FIELDS, 23, "Moon phase: ", data[i].moonPhase, 2);
            printIfEnabled(output, OpenMeteoConfig::DAILY_FIELDS, 24, "Moonrise: ", data[i].moonrise);
            printIfEnabled(output, OpenMeteoConfig::DAILY_FIELDS, 25, "Moonset: ", data[i].moonset);

            output.println();
        }
    }

} // namespace MeteoPrint