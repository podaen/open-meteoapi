/*
 Name:		open_meteoapi.cpp
 Created:	10/22/2026 9:29:21 PM
 Author:	Daen
 Documentation: https://open-meteo.com/en/docs
*/

#include "open_meteoapi.h"
#include "open_meteoapi_config.h"
#include <JsonListener.h>
#include <JsonStreamingParser.h>


namespace {
    //const char* DAILY_FIELDS =
    //    "temperature_2m_min,temperature_2m_max,sunrise,sunset,rain_sum,"
    //    "snowfall_sum,wind_gusts_10m_max,wind_speed_10m_max,moon_phase,"
    //    "wind_direction_10m_dominant,apparent_temperature_max,"
    //    "apparent_temperature_min,moonrise,weather_code";
    //const char* HOURLY_FIELDS =
    //    "temperature_2m,weather_code,rain,snowfall,relative_humidity_2m";
    //const char* CURRENT_FIELDS =
    //    "temperature_2m,weather_code,rain,snowfall,relative_humidity_2m";  

    enum ErrorCode {
        ERR_NOT_INITIALIZED = -1001,
        ERR_BAD_ARGUMENT = -1002,
        ERR_TRANSPORT = -1003,
        ERR_JSON = -1004,
        ERR_MISSING_DATA = -1005
    };

    enum DataKind { KIND_DAILY, KIND_HOURLY, KIND_CURRENT };
    enum Section { SECTION_NONE, SECTION_DAILY, SECTION_HOURLY, SECTION_CURRENT };

    float parseFloatValue(const String& value) {
        return value == "null" || value.length() == 0 ? NAN : value.toFloat();
    }
    int parseIntValue(const String& value) {
        return value == "null" || value.length() == 0 ? -1 : value.toInt();
    }
    void copyString(char* destination, size_t capacity, const String& source) {
        if (!capacity) return;
        source.toCharArray(destination, capacity);
        destination[capacity - 1] = '\0';
    }
}

// Converts streaming parser callbacks directly into the caller's result structs.
class OpenMeteoJsonListener : public JsonListener {
public:
    OpenMeteoJsonListener(DataKind kind, void* output, uint8_t count)
        : _kind(kind), _output(output), _count(count) {
    }

    void whitespace(char) override {}
    void startDocument() override { _depth = 0; }
    void key(String key) override {
        _key = key;
        if (_depth == 1) {
            if (_kind == KIND_DAILY && key == "daily") _pending = SECTION_DAILY;
            else if (_kind == KIND_HOURLY && key == "hourly") _pending = SECTION_HOURLY;
            else if (_kind == KIND_CURRENT && key == "current") _pending = SECTION_CURRENT;
        }
    }
    void value(String value) override {
        if (_section == SECTION_NONE) return;
        if (_kind == KIND_CURRENT) {
            if (_depth == 2) assignCurrent(_key, value);
            return;
        }
        if (_depth == 2 && _inArray) {
            if (_arrayIndex < _count) assignArray(_key, _arrayIndex, value);
            ++_arrayIndex;
        }
    }
    void endArray() override {
        if (_inArray && _key == "time") _timeCount = _arrayIndex;
        _inArray = false;
    }
    void endObject() override {
        if (_depth == 2 && _section != SECTION_NONE) _section = SECTION_NONE;
        if (_depth > 0) --_depth;
    }
    void endDocument() override { _complete = true; }
    void startArray() override {
        if (_section != SECTION_NONE && _depth == 2) {
            _inArray = true;
            _arrayIndex = 0;
        }
    }
    void startObject() override {
        ++_depth;
        if (_depth == 2 && _pending != SECTION_NONE) {
            _section = _pending;
            _pending = SECTION_NONE;
            _sectionSeen = true;
        }
    }

    bool complete() const { return _complete; }
    bool hasExpectedData() const {
        if (!_complete || !_sectionSeen) return false;
        if (_kind == KIND_CURRENT) {
            const OpenMeteoCurrentData* data = static_cast<OpenMeteoCurrentData*>(_output);
            return data && data->time[0] != '\0';
        }
        return _timeCount >= _count;
    }

private:
    DataKind _kind;
    void* _output;
    uint8_t _count;
    int _depth = 0;
    Section _pending = SECTION_NONE;
    Section _section = SECTION_NONE;
    String _key;
    bool _inArray = false;
    bool _complete = false;
    bool _sectionSeen = false;
    uint8_t _arrayIndex = 0;
    uint8_t _timeCount = 0;

    //void assignCurrent(const String& key, const String& value) {
    //    OpenMeteoCurrentData* d = static_cast<OpenMeteoCurrentData*>(_output);
    //    if (key == "time") copyString(d->time, sizeof(d->time), value);
    //    else if (key == "temperature_2m") d->temperature = parseFloatValue(value);
    //    else if (key == "weather_code") d->weatherCode = parseIntValue(value);
    //    else if (key == "rain") d->rain = parseFloatValue(value);
    //    else if (key == "snowfall") d->snowfall = parseFloatValue(value);
    //    else if (key == "relative_humidity_2m") d->relativeHumidity = parseFloatValue(value);
    //}
    void assignCurrent(const String& key, const String& value) {
        OpenMeteoCurrentData* d = static_cast<OpenMeteoCurrentData*>(_output);
        if (key == "time") copyString(d->time, sizeof(d->time), value);
        else if (key == "temperature_2m") d->temperature = parseFloatValue(value);
        else if (key == "relative_humidity_2m") d->relativeHumidity = parseFloatValue(value);
        else if (key == "apparent_temperature") d->apparentTemperature = parseFloatValue(value);
        else if (key == "is_day") d->isDay = parseIntValue(value);
        else if (key == "precipitation") d->precipitation = parseFloatValue(value);
        else if (key == "rain") d->rain = parseFloatValue(value);
        else if (key == "showers") d->showers = parseFloatValue(value);
        else if (key == "snowfall") d->snowfall = parseFloatValue(value);
        else if (key == "snow_depth") d->snowDepth = parseFloatValue(value);
        else if (key == "weather_code") d->weatherCode = parseIntValue(value);
        else if (key == "cloud_cover") d->cloudCover = parseFloatValue(value);
        else if (key == "pressure_msl") d->pressureMsl = parseFloatValue(value);
        else if (key == "surface_pressure") d->surfacePressure = parseFloatValue(value);
        else if (key == "wind_speed_10m") d->windSpeed = parseFloatValue(value);
        else if (key == "wind_direction_10m") d->windDirection = parseFloatValue(value);
        else if (key == "wind_gusts_10m") d->windGusts = parseFloatValue(value);
    }

    //void assignArray(const String& key, uint8_t i, const String& value) {
    //    if (_kind == KIND_DAILY) {
    //        OpenMeteoDailyData* d = static_cast<OpenMeteoDailyData*>(_output);
    //        if (key == "time") copyString(d[i].date, sizeof(d[i].date), value);
    //        else if (key == "temperature_2m_min") d[i].temperatureMin = parseFloatValue(value);
    //        else if (key == "temperature_2m_max") d[i].temperatureMax = parseFloatValue(value);
    //        else if (key == "sunrise") copyString(d[i].sunrise, sizeof(d[i].sunrise), value);
    //        else if (key == "sunset") copyString(d[i].sunset, sizeof(d[i].sunset), value);
    //        else if (key == "rain_sum") d[i].rainSum = parseFloatValue(value);
    //        else if (key == "snowfall_sum") d[i].snowfallSum = parseFloatValue(value);
    //        else if (key == "wind_gusts_10m_max") d[i].windGustsMax = parseFloatValue(value);
    //        else if (key == "wind_speed_10m_max") d[i].windSpeedMax = parseFloatValue(value);
    //        else if (key == "moon_phase") d[i].moonPhase = parseFloatValue(value);
    //        else if (key == "wind_direction_10m_dominant") d[i].windDirectionDominant = parseFloatValue(value);
    //        else if (key == "apparent_temperature_max") d[i].apparentTemperatureMax = parseFloatValue(value);
    //        else if (key == "apparent_temperature_min") d[i].apparentTemperatureMin = parseFloatValue(value);
    //        else if (key == "moonrise") copyString(d[i].moonrise, sizeof(d[i].moonrise), value);
    //        else if (key == "weather_code") d[i].weatherCode = parseIntValue(value);
    //    }
    //    else {
    //        OpenMeteoHourlyData* d = static_cast<OpenMeteoHourlyData*>(_output);
    //        if (key == "time") copyString(d[i].time, sizeof(d[i].time), value);
    //        else if (key == "temperature_2m") d[i].temperature = parseFloatValue(value);
    //        else if (key == "weather_code") d[i].weatherCode = parseIntValue(value);
    //        else if (key == "rain") d[i].rain = parseFloatValue(value);
    //        else if (key == "snowfall") d[i].snowfall = parseFloatValue(value);
    //        else if (key == "relative_humidity_2m") d[i].relativeHumidity = parseFloatValue(value);
    //        else if (key == "wind_speed_10m") d[i].windSpeed = parseFloatValue(value);
    //    }
    //}
    void assignArray(const String& key, uint8_t i, const String& value) {
        if (_kind == KIND_DAILY) {
            OpenMeteoDailyData* d = static_cast<OpenMeteoDailyData*>(_output);
            if (key == "time") copyString(d[i].date, sizeof(d[i].date), value);
            else if (key == "weather_code") d[i].weatherCode = parseIntValue(value);
            else if (key == "temperature_2m_max") d[i].temperatureMax = parseFloatValue(value);
            else if (key == "temperature_2m_min") d[i].temperatureMin = parseFloatValue(value);
            else if (key == "apparent_temperature_max") d[i].apparentTemperatureMax = parseFloatValue(value);
            else if (key == "apparent_temperature_min") d[i].apparentTemperatureMin = parseFloatValue(value);
            else if (key == "sunrise") copyString(d[i].sunrise, sizeof(d[i].sunrise), value);
            else if (key == "sunset") copyString(d[i].sunset, sizeof(d[i].sunset), value);
            else if (key == "daylight_duration") d[i].daylightDuration = parseFloatValue(value);
            else if (key == "sunshine_duration") d[i].sunshineDuration = parseFloatValue(value);
            else if (key == "rain_sum") d[i].rainSum = parseFloatValue(value);
            else if (key == "snowfall_sum") d[i].snowfallSum = parseFloatValue(value);
            else if (key == "precipitation_sum") d[i].precipitationSum = parseFloatValue(value);
            else if (key == "showers_sum") d[i].showersSum = parseFloatValue(value);
            else if (key == "precipitation_hours") d[i].precipitationHours = parseFloatValue(value);
            else if (key == "precipitation_probability_max") d[i].precipitationProbabilityMax = parseFloatValue(value);
            else if (key == "precipitation_probability_mean") d[i].precipitationProbabilityMean = parseFloatValue(value);
            else if (key == "shortwave_radiation_sum") d[i].shortwaveRadiationSum = parseFloatValue(value);
            else if (key == "et0_fao_evapotranspiration") d[i].et0FaoEvapotranspiration = parseFloatValue(value);
            else if (key == "uv_index_max") d[i].uvIndexMax = parseFloatValue(value);
            else if (key == "uv_index_clear_sky_max") d[i].uvIndexClearSkyMax = parseFloatValue(value);
            else if (key == "wind_speed_10m_max") d[i].windSpeedMax = parseFloatValue(value);
            else if (key == "wind_gusts_10m_max") d[i].windGustsMax = parseFloatValue(value);
            else if (key == "wind_direction_10m_dominant") d[i].windDirectionDominant = parseFloatValue(value);
            else if (key == "moon_phase") d[i].moonPhase = parseFloatValue(value);
            else if (key == "moonrise") copyString(d[i].moonrise, sizeof(d[i].moonrise), value);
            else if (key == "moonset") copyString(d[i].moonset, sizeof(d[i].moonset), value);
        }
        else {
            OpenMeteoHourlyData* d = static_cast<OpenMeteoHourlyData*>(_output);
            if (key == "time") copyString(d[i].time, sizeof(d[i].time), value);
            else if (key == "temperature_2m") d[i].temperature = parseFloatValue(value);
            else if (key == "relative_humidity_2m") d[i].relativeHumidity = parseFloatValue(value);
            else if (key == "dew_point_2m") d[i].dewPoint = parseFloatValue(value);
            else if (key == "apparent_temperature") d[i].apparentTemperature = parseFloatValue(value);
            else if (key == "precipitation_probability") d[i].precipitationProbability = parseFloatValue(value);
            else if (key == "precipitation") d[i].precipitation = parseFloatValue(value);
            else if (key == "rain") d[i].rain = parseFloatValue(value);
            else if (key == "showers") d[i].showers = parseFloatValue(value);
            else if (key == "snowfall") d[i].snowfall = parseFloatValue(value);
            else if (key == "snow_depth") d[i].snowDepth = parseFloatValue(value);
            else if (key == "weather_code") d[i].weatherCode = parseIntValue(value);
            else if (key == "pressure_msl") d[i].pressureMsl = parseFloatValue(value);
            else if (key == "surface_pressure") d[i].surfacePressure = parseFloatValue(value);
            else if (key == "cloud_cover") d[i].cloudCover = parseFloatValue(value);
            else if (key == "cloud_cover_low") d[i].cloudCoverLow = parseFloatValue(value);
            else if (key == "cloud_cover_mid") d[i].cloudCoverMid = parseFloatValue(value);
            else if (key == "cloud_cover_high") d[i].cloudCoverHigh = parseFloatValue(value);
            else if (key == "visibility") d[i].visibility = parseFloatValue(value);
            else if (key == "evapotranspiration") d[i].evapotranspiration = parseFloatValue(value);
            else if (key == "et0_fao_evapotranspiration") d[i].et0FaoEvapotranspiration = parseFloatValue(value);
            else if (key == "vapour_pressure_deficit") d[i].vapourPressureDeficit = parseFloatValue(value);
            else if (key == "wind_speed_10m") d[i].windSpeed = parseFloatValue(value);
            else if (key == "wind_speed_80m") d[i].windSpeed80m = parseFloatValue(value);
            else if (key == "wind_speed_120m") d[i].windSpeed120m = parseFloatValue(value);
            else if (key == "wind_speed_180m") d[i].windSpeed180m = parseFloatValue(value);
            else if (key == "wind_direction_10m") d[i].windDirection = parseFloatValue(value);
            else if (key == "wind_direction_80m") d[i].windDirection80m = parseFloatValue(value);
            else if (key == "wind_direction_120m") d[i].windDirection120m = parseFloatValue(value);
            else if (key == "wind_direction_180m") d[i].windDirection180m = parseFloatValue(value);
            else if (key == "wind_gusts_10m") d[i].windGusts = parseFloatValue(value);
            else if (key == "is_day") d[i].isDay = parseIntValue(value);
            else if (key == "shortwave_radiation") d[i].shortwaveRadiation = parseFloatValue(value);
            else if (key == "direct_radiation") d[i].directRadiation = parseFloatValue(value);
            else if (key == "diffuse_radiation") d[i].diffuseRadiation = parseFloatValue(value);
            else if (key == "direct_normal_irradiance") d[i].directNormalIrradiance = parseFloatValue(value);
            else if (key == "global_tilted_irradiance") d[i].globalTiltedIrradiance = parseFloatValue(value);
            else if (key == "terrestrial_radiation") d[i].terrestrialRadiation = parseFloatValue(value);
            else if (key == "uv_index") d[i].uvIndex = parseFloatValue(value);
            else if (key == "uv_index_clear_sky") d[i].uvIndexClearSky = parseFloatValue(value);
            else if (key == "soil_temperature_0cm") d[i].soilTemperature0cm = parseFloatValue(value);
            else if (key == "soil_temperature_6cm") d[i].soilTemperature6cm = parseFloatValue(value);
            else if (key == "soil_temperature_18cm") d[i].soilTemperature18cm = parseFloatValue(value);
            else if (key == "soil_temperature_54cm") d[i].soilTemperature54cm = parseFloatValue(value);
            else if (key == "soil_moisture_0_to_1cm") d[i].soilMoisture0To1cm = parseFloatValue(value);
            else if (key == "soil_moisture_1_to_3cm") d[i].soilMoisture1To3cm = parseFloatValue(value);
            else if (key == "soil_moisture_3_to_9cm") d[i].soilMoisture3To9cm = parseFloatValue(value);
            else if (key == "soil_moisture_9_to_27cm") d[i].soilMoisture9To27cm = parseFloatValue(value);
            else if (key == "soil_moisture_27_to_81cm") d[i].soilMoisture27To81cm = parseFloatValue(value);
        }
    }
};

open_meteoapi::open_meteoapi()
    : _client(nullptr),
    _caCert(nullptr),
    _latitude(OpenMeteoConfig::LATITUDE),
    _longitude(OpenMeteoConfig::LONGITUDE),
    _forecastDays(OpenMeteoConfig::FORECAST_DAYS),
    _timeout(30000),
    _lastRequest(0),
    _lastError(0) {
    _lastRequestSection[0] = '\0';
    _transportError[0] = '\0';

    strlcpy(_timezone, OpenMeteoConfig::TIMEZONE, sizeof(_timezone));
    strlcpy(_temperatureUnit, OpenMeteoConfig::TEMPERATURE_UNIT, sizeof(_temperatureUnit));
    strlcpy(_windSpeedUnit, OpenMeteoConfig::WIND_SPEED_UNIT, sizeof(_windSpeedUnit));
    strlcpy(_precipitationUnit, OpenMeteoConfig::PRECIPITATION_UNIT, sizeof(_precipitationUnit));
}
void open_meteoapi::begin(WiFiClientSecure& client) {
    begin(
        client,
        OpenMeteoConfig::LATITUDE,
        OpenMeteoConfig::LONGITUDE,
        OpenMeteoConfig::TIMEZONE);
}

void open_meteoapi::begin(WiFiClientSecure& client, float latitude, float longitude,const char* timezone) {
    _client = &client;
    _latitude = latitude;
    _longitude = longitude;
    strlcpy(_timezone, timezone ? timezone : "auto", sizeof(_timezone));
    if (_caCert) _client->setCACert(_caCert);
}

void open_meteoapi::setCACert(const char* rootCA) {
    _caCert = rootCA;
    if (_client && _caCert) _client->setCACert(_caCert);
}

void open_meteoapi::setTemperatureUnit(const char* unit) {
    strlcpy(_temperatureUnit, unit ? unit : "celsius", sizeof(_temperatureUnit));
}
void open_meteoapi::setWindSpeedUnit(const char* unit) {
    strlcpy(_windSpeedUnit, unit ? unit : "kmh", sizeof(_windSpeedUnit));
}
void open_meteoapi::setPrecipitationUnit(const char* unit) {
    strlcpy(_precipitationUnit, unit ? unit : "mm", sizeof(_precipitationUnit));
}
void open_meteoapi::setForecastDays(uint8_t days) {
    _forecastDays = constrain(days, 1, OPEN_METEO_MAX_DAILY);
}
void open_meteoapi::setTimeout(uint16_t milliseconds) { _timeout = milliseconds; }

const char* open_meteoapi::lastErrorMessage() const {
    if (_lastError == ERR_TRANSPORT && _transportError[0]) return _transportError;
    switch (_lastError) {
    case 0: return "Success";
    case ERR_NOT_INITIALIZED: return "Call begin() before requesting data";
    case ERR_BAD_ARGUMENT: return "Invalid output buffer or item count";
    case ERR_TRANSPORT: return "HTTP transport or connection error";
    case ERR_JSON: return "Could not parse Open-Meteo JSON";
    case ERR_MISSING_DATA: return "Response is missing expected data";
    default: return _lastError < 0 ? "Library error" : "HTTP server error";
    }
}

String open_meteoapi::encode(const char* value) {
    String result;
    if (!value) return result;
    while (*value) {
        const char c = *value++;
        if (c == ' ') result += "%20";
        else if (c == '/') result += "%2F";
        else if (c == '+') result += "%2B";
        else result += c;
    }
    return result;
}

String makeFieldList(const OpenMeteoConfig::VariableOption* options,size_t optionCount) {
    String fields;

    for (size_t i = 0; i < optionCount; ++i) {
        if (!options[i].enabled) {
            continue;
        }

        if (fields.length() > 0) {
            fields += ',';
        }

        fields += options[i].name;
    }

    return fields;
}

String open_meteoapi::makeUrl(const char* section, const char* variables, uint8_t count) {
    String url = "https://api.open-meteo.com/v1/forecast?latitude=";
    url += String(_latitude, 4);
    url += "&longitude=";
    url += String(_longitude, 4);
    url += '&';
    url += section;
    url += '=';
    url += variables;
    url += "&timezone=";
    url += encode(_timezone);
    url += "&forecast_days=";
    url += String(_forecastDays);
    url += "&temperature_unit=";
    url += _temperatureUnit;
    url += "&wind_speed_unit=";
    url += _windSpeedUnit;
    url += "&precipitation_unit=";
    url += _precipitationUnit;
    url += "&timeformat=";
    url += OpenMeteoConfig::TIME_FORMAT;
    if (OpenMeteoConfig::ELEVATION[0] != '\0' &&
        strcmp(OpenMeteoConfig::ELEVATION, "auto") != 0) {
        url += "&elevation=";
        url += encode(OpenMeteoConfig::ELEVATION);
    }
    url += "&cell_selection=";
    url += encode(OpenMeteoConfig::CELL_SELECTION);

    if (OpenMeteoConfig::MODEL[0] != '\0') {
        url += "&models=";
        url += encode(OpenMeteoConfig::MODEL);
    }

    if (OpenMeteoConfig::PAST_DAYS > 0) {
        url += "&past_days=";
        url += String(OpenMeteoConfig::PAST_DAYS);
    }

    if (strcmp(section, "hourly") == 0) {
        url += "&forecast_hours=";
        url += String(count);
    }

    return url;
}

int open_meteoapi::request(const char* section,const char* variables,uint8_t count,OpenMeteoJsonListener& listener) {
    if (!_client) {
        return _lastError = ERR_NOT_INITIALIZED;
    }

    const uint32_t now = millis();

    if (_lastRequest != 0 &&
        _lastError == 0 &&
        interval != 0 &&
        strcmp(_lastRequestSection, section) == 0 &&
        static_cast<uint32_t>(now - _lastRequest) < interval) {
        return 0;
    }

    _transportError[0] = '\0';

    HTTPClient http;
    http.setTimeout(_timeout);

    const String url = makeUrl(section, variables, count);
    //Serial.println(url);

    if (!http.begin(*_client, url)) {
        strlcpy(
            _transportError,
            "HTTPClient rejected the URL/client",
            sizeof(_transportError));

        return _lastError = ERR_TRANSPORT;
    }

    const int status = http.GET();

    if (status <= 0) {
        const String detail = HTTPClient::errorToString(status);

        strlcpy(
            _transportError,
            detail.c_str(),
            sizeof(_transportError));

        http.end();
        return _lastError = ERR_TRANSPORT;
    }

    if (status != HTTP_CODE_OK) {
        http.end();
        return _lastError = status;
    }

    JsonStreamingParser parser;
    parser.setListener(&listener);

    Stream& stream = http.getStream();
    const uint32_t started = millis();

    while (!listener.complete() &&
        millis() - started < _timeout) {
        while (stream.available() && !listener.complete()) {
            parser.parse(static_cast<char>(stream.read()));
        }

        if (!listener.complete() && _client->connected()) {
            delay(1);
        }
        else if (!stream.available()) {
            break;
        }
    }

    http.end();

    if (!listener.complete()) {
        return _lastError = ERR_JSON;
    }

    if (!listener.hasExpectedData()) {
        return _lastError = ERR_MISSING_DATA;
    }

    _lastRequest = millis();
    strlcpy(
        _lastRequestSection,
        section,
        sizeof(_lastRequestSection));
    _lastError = 0;
    return 0;
}

int open_meteoapi::getDaily(OpenMeteoDailyData* out, uint8_t count) {
    if (!out || count == 0 || count > OPEN_METEO_MAX_DAILY)
        return _lastError = ERR_BAD_ARGUMENT;
    setForecastDays(count);
    OpenMeteoJsonListener listener(KIND_DAILY, out, count);
    //return request("daily", DAILY_FIELDS, count, listener);
    //return request("daily", OpenMeteoConfig::DAILY_FIELDS, count, listener);
    String fields = makeFieldList(OpenMeteoConfig::DAILY_FIELDS,sizeof(OpenMeteoConfig::DAILY_FIELDS) / sizeof(OpenMeteoConfig::DAILY_FIELDS[0]));
    if (fields.length() == 0) return _lastError = ERR_BAD_ARGUMENT;
    return request("daily", fields.c_str(), count, listener);
}

int open_meteoapi::getHourly(OpenMeteoHourlyData* out, uint8_t count) {
    if (!out || count == 0 || count > OPEN_METEO_MAX_HOURLY)
        return _lastError = ERR_BAD_ARGUMENT;
    OpenMeteoJsonListener listener(KIND_HOURLY, out, count);
    //return request("hourly", HOURLY_FIELDS, count, listener);
    //return request("hourly", OpenMeteoConfig::HOURLY_FIELDS, count, listener);
    String fields = makeFieldList(OpenMeteoConfig::HOURLY_FIELDS,sizeof(OpenMeteoConfig::HOURLY_FIELDS) / sizeof(OpenMeteoConfig::HOURLY_FIELDS[0]));
    if (fields.length() == 0) return _lastError = ERR_BAD_ARGUMENT;
    return request("hourly", fields.c_str(), count, listener);
}

int open_meteoapi::getCurrent(OpenMeteoCurrentData* out) {
    if (!out) return _lastError = ERR_BAD_ARGUMENT;
    OpenMeteoJsonListener listener(KIND_CURRENT, out, 1);
    //return request("current", CURRENT_FIELDS, 1, listener);
    //return request("current", OpenMeteoConfig::CURRENT_FIELDS, 1, listener);
    String fields = makeFieldList(OpenMeteoConfig::CURRENT_FIELDS,sizeof(OpenMeteoConfig::CURRENT_FIELDS) / sizeof(OpenMeteoConfig::CURRENT_FIELDS[0]));
    if (fields.length() == 0) return _lastError = ERR_BAD_ARGUMENT;
    return request("current", fields.c_str(), 1, listener);
}