#pragma once
#ifndef OPEN_METEOAPI_CONFIG_H
#define OPEN_METEOAPI_CONFIG_H

#if defined(__has_include)
#if __has_include("open_meteoapi_custom_config.h")
#include "open_meteoapi_custom_config.h"
#define OPEN_METEOAPI_CUSTOM_CONFIG_USED
#endif
#endif

#ifndef OPEN_METEOAPI_CUSTOM_CONFIG_USED

#include <stdint.h>

#define DEBUG 1  // Set to 0 to remove debug output

#if DEBUG
#define D_SerialBegin(...) Serial.begin(__VA_ARGS__)
#define D_print(...)       Serial.print(__VA_ARGS__)
#define D_write(...)       Serial.write(__VA_ARGS__)
#define D_println(...)     Serial.println(__VA_ARGS__)
#define D_printf(...)      Serial.printf(__VA_ARGS__)
#else
#define D_SerialBegin(...)
#define D_print(...)
#define D_write(...)
#define D_println(...)
#define D_printf(...)
#endif

namespace OpenMeteoConfig {
    // Location, search and copy from https://open-meteo.com/en/docs
    static const float LATITUDE = 50.741f;
    static const float LONGITUDE = 4.0067f;
    static const char* const ELEVATION = "auto";

    // Time and forecast range, for timezone see https://open-meteo.com/en/docs
    static const char* const TIMEZONE = "Europe/Berlin";
    static const char* const TIME_FORMAT = "iso8601";
    static const uint8_t HOURLY_GET_COUNT = 8;   //how many hour to download (max 48)
    static const uint8_t DAILY_GET_COUNT = 1; // how many days forcast to download
    static const uint8_t DAILY_PAST_GET_COUNT = 0; //past days

    // Units and optional API selections
    static const char* const TEMPERATURE_UNIT = "celsius";
    static const char* const WIND_SPEED_UNIT = "kmh";
    static const char* const PRECIPITATION_UNIT = "mm";
    static const char* const CELL_SELECTION = "land";
    static const char* const MODEL = "";

    static const char* const OPEN_METEO_API_KEY = "";

    // Requested weather variables
    struct VariableOption {
        const char* name;
        bool enabled;
    };

    static const VariableOption CURRENT_FIELDS[] = {
        { "temperature_2m", true },
        { "relative_humidity_2m", true },
        { "apparent_temperature", false },
        { "is_day", false },
        { "precipitation", false },
        { "rain", true },
        { "showers", false },
        { "snowfall", true },
        { "snow_depth", false },
        { "weather_code", true },
        { "cloud_cover", false },
        { "pressure_msl", false },
        { "surface_pressure", false },
        { "wind_speed_10m", false },
        { "wind_direction_10m", false },
        { "wind_gusts_10m", false }
    };

    static const VariableOption HOURLY_FIELDS[] = {
        { "temperature_2m", true },
        { "relative_humidity_2m", true },
        { "dew_point_2m", false },
        { "apparent_temperature", false },
        { "precipitation_probability", false },
        { "precipitation", false },
        { "rain", true },
        { "showers", false },
        { "snowfall", true },
        { "snow_depth", false },
        { "weather_code", true },
        { "pressure_msl", false },
        { "surface_pressure", false },
        { "cloud_cover", true },
        { "cloud_cover_low", false },
        { "cloud_cover_mid", false },
        { "cloud_cover_high", false },
        { "visibility", false },
        { "evapotranspiration", false },
        { "et0_fao_evapotranspiration", false },
        { "vapour_pressure_deficit", false },
        { "wind_speed_10m", true },
        { "wind_speed_80m", false },
        { "wind_speed_120m", false },
        { "wind_speed_180m", false },
        { "wind_direction_10m", false },
        { "wind_direction_80m", false },
        { "wind_direction_120m", false },
        { "wind_direction_180m", false },
        { "wind_gusts_10m", false },
        { "is_day", true },
        { "shortwave_radiation", false },
        { "direct_radiation", false },
        { "diffuse_radiation", false },
        { "direct_normal_irradiance", false },
        { "global_tilted_irradiance", false },
        { "terrestrial_radiation", false },
        { "uv_index", false },
        { "uv_index_clear_sky", false },
        { "soil_temperature_0cm", true },
        { "soil_temperature_6cm", false },
        { "soil_temperature_18cm", false },
        { "soil_temperature_54cm", false },
        { "soil_moisture_0_to_1cm", false },
        { "soil_moisture_1_to_3cm", false },
        { "soil_moisture_3_to_9cm", false },
        { "soil_moisture_9_to_27cm", false },
        { "soil_moisture_27_to_81cm", false }
    };

    static const VariableOption DAILY_FIELDS[] = {
        { "weather_code", true },
        { "temperature_2m_max", true },
        { "temperature_2m_min", true },
        { "apparent_temperature_max", true },
        { "apparent_temperature_min", true },
        { "sunrise", true },
        { "sunset", true },
        { "daylight_duration", false },
        { "sunshine_duration", false },
        { "precipitation_sum", false },
        { "rain_sum", true },
        { "showers_sum", false },
        { "snowfall_sum", true },
        { "precipitation_hours", false },
        { "precipitation_probability_max", false },
        { "precipitation_probability_mean", false },
        { "shortwave_radiation_sum", false },
        { "et0_fao_evapotranspiration", false },
        { "uv_index_max", false },
        { "uv_index_clear_sky_max", false },
        { "wind_speed_10m_max", true },
        { "wind_gusts_10m_max", true },
        { "wind_direction_10m_dominant", true },
        { "moon_phase", true },
        { "moonrise", true },
        { "moonset", false }
    };
}
namespace OpenMeteoAppConfig {
    /*MULTI-LOCATIONS*/
    struct AppWeatherLocation {
        const char* name;
        float latitude;
        float longitude;
        const char* timezone;
    };

    //Multi Location, see https://open-meteo.com/en/docs
    static const AppWeatherLocation LOCATIONS[] = {
        { "London", 51.5074f, -0.1278f, "Europe/London" },
        { "New York", 40.7128f, -74.0060f, "America/New_York" },
        { "Tokyo", 35.6762f, 139.6503f, "Asia/Tokyo" }
    };

    static const uint8_t LOCATION_COUNT =
        sizeof(LOCATIONS) / sizeof(LOCATIONS[0]);

    // Device clock settings. Not Open-Meteo API configuration. 
    static const char* const NTP_SERVER = "pool.ntp.org";
    static const char* const TZ_INFO = "CET-1CEST,M3.5.0,M10.5.0/3"; //search your time zone and copy and replace  https://github.com/nayarsystems/posix_tz_db/blob/master/zones.csv
    static const uint32_t TIME_SYNC_INTERVAL_MS = 86400000UL; //once a day

    static const char* const DAYS_OF_THE_WEEK[7] = {
    "Su", "Mo", "Tu", "We", "Th", "Fr", "Sa"
    };

    static const char* const MONTHS[12] = {
    "Jan", "Feb", "Mar", "Apr", "May", "Jun",
    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
    };

    // Application weather polling. Not API query configuration.
    static const uint32_t INITIAL_HOURLY_DELAY_MS = 10000UL; // on boot esp
    static const uint32_t INITIAL_DAILY_DELAY_MS = 20000UL;  // on boot esp

    static const uint32_t CURRENT_FETCH_INTERVAL_MS = 300000UL; //download interval
    static const uint32_t HOURLY_FETCH_INTERVAL_MS = 900000UL; //download interval
    static const uint32_t DAILY_FETCH_INTERVAL_MS = 3600000UL; //download interval

    static const uint32_t REQUEST_RETRY_INTERVAL_MS = 10000UL; //on fail request

    static const uint32_t LOCATION_ROTATION_INTERVAL_MS = 30000UL; // change location interval

    //API query configuration
    //static const uint32_t WEATHER_REQUEST_INTERVAL = 15UL * 60UL * 1000UL;//part of main open_meteoapi.h (not Application weather polling )

    // Weather task scheduling resolution.
    static const uint32_t WEATHER_TASK_INTERVAL_MS = 1000UL;

    ////// Application display and storage settings. Not Open-Meteo API configuration.
    static const uint8_t HOURLY_DISPLAY_COUNT = 5; //Display hourly   (not the same as download data OpenMeteoConfig::HOURLY_GET_COUNT)
    static const uint8_t DAILY_DISPLAY_COUNT = 1; //Display daily    (not the same as download data OpenMeteoConfig::DAILY_GET_COUNT)

    // HTTPS client behavior and API query configuration.
    static const uint16_t HTTP_TIMEOUT_MS = 15000;
}
#endif // OPEN_METEOAPI_CUSTOM_CONFIG_USED
#endif // OPEN_METEOAPI_CONFIG_H