# Open-Meteo ESP32 library

This is a non-blocking library for retrieving current, hourly, and daily weather data, as well as time and date information. Configure the requested data in `src/open_meteoapi_config.h`. To keep custom settings when updating the library, use a project-local `open_meteoapi_custom_config.h` as described below.

Leave `CUSTOMCONFIG` undefined for the default setup. `open_meteoapi_config.h` automatically includes a project-local `open_meteoapi_custom_config.h` when present; define `CUSTOMCONFIG` only when you want `open_meteoapi.h` to include that file directly.

The library schedules the data for you. You only have to create your display layout; the data is updated automatically.

For heavier workloads, choose an appropriate [Open-Meteo subscription plan](https://open-meteo.com/en/pricing) and adapt the configuration.

## How to use

To request current weather and synchronize the device clock, call:

```cpp
timeData.updateTimeSync();
weatherData.updateAllWeatherData(true, false, false);
```

In the display examples, `PlotCurrentWeatherAndTime()` renders the returned data. This helper is part of the example sketch, not the library API.

### Keep custom configuration when updating

1. Copy [`src/open_meteoapi_config.h`](https://github.com/podaen/open-meteoapi/blob/master/src/open_meteoapi_config.h) into your sketch folder and rename the copy to `open_meteoapi_custom_config.h`.
2. In the copy, replace the opening include-detection and `OPEN_METEOAPI_CUSTOM_CONFIG_USED` wrapper with this guard and include:

   ```cpp
   #pragma once
   #ifndef OPEN_METEOAPI_CUSTOM_CONFIG_H
   #define OPEN_METEOAPI_CUSTOM_CONFIG_H

   #include <stdint.h>
   ```

3. Keep the configuration declarations from the copied file, then replace its final two `#endif` lines with:

   ```cpp
   #endif // OPEN_METEOAPI_CUSTOM_CONFIG_H
   ```

4. Edit the values and enabled fields in the copied configuration. For example:

   ```cpp
   namespace OpenMeteoConfig {
       static const uint8_t HOURLY_GET_COUNT = 8;
       static const uint8_t DAILY_GET_COUNT = 1;
       static const uint8_t DAILY_PAST_GET_COUNT = 0;
   }
   ```

   Select the requested weather variables by changing each entry's `enabled` value in `CURRENT_FIELDS`, `HOURLY_FIELDS`, and `DAILY_FIELDS`. The copied header contains the complete declarations required by the library; retain them when editing it. See the [Open-Meteo API docs](https://open-meteo.com/en/docs) for supported variables, units, and options.


## How to install

1. Install [Arduino IDE 2](https://www.arduino.cc/en/software/) or the arduino framework in platformIO and use coding software of you choice (eg Visual Micro, PlatformIO, ...) 
2. install the [arduino ESP core files](https://github.com/espressif/arduino-esp32) in arduino IDE or manualy.
3. Install the [JsonStreamingParser](https://github.com/podaen/json-streaming-parser)  dependency for low-memory streaming behavior, download and install it as a ZIP library.
4. Install this library by selecting **Sketch → Include Library → Add .ZIP Library…** and choosing the Open-Meteo library ZIP.
5. Include `<open_meteoapi.h>` in your sketch.
6. For HTTPS certificate verification, create the certificate header described below, call `weather.setCACert(rootCA)`, and synchronize the ESP32 clock after Wi-Fi connects.

To run `examples/basic`, set `wifiSsid` and `wifiPassword` in the sketch to your Wi-Fi credentials and create `Cert_open-meteo.h` alongside it as described below.

## Prepare the PEM root certificate

You do not create or sign a certificate yourself. Download the public root CA certificate that the server's certificate chain connects to. For the chain used by this example, use the official **ISRG Root X1 self-signed PEM** from [Let's Encrypt's certificate page](https://letsencrypt.org/ca/certificates/).

1. Open the Let's Encrypt certificate page and find **ISRG Root X1**. Use the **PEM** download for the **self-signed** certificate, not a cross-signed version.
2. Open the downloaded PEM file in a text editor. It should contain a certificate block beginning with `-----BEGIN CERTIFICATE-----` and ending with `-----END CERTIFICATE-----`.
3. In the folder containing your Arduino `.ino` sketch, create a file named `Cert_open-meteo.h`.
4. Add a raw string containing the certificate to that header. Replace the placeholder below with the complete base64 body from the downloaded PEM before compiling:

   ```cpp
   #pragma once
   #ifndef CERT_H
   #define CERT_H

   static const char rootCA[] = R"PEM(
   -----BEGIN CERTIFICATE-----
   PASTE THE COMPLETE BASE64 CERTIFICATE BODY HERE
   -----END CERTIFICATE-----
   )PEM";

   #endif
   ```

The placeholder is not a valid certificate. Do not compile or deploy with it; use the complete official PEM body.

5. Keep the PEM boundary lines exactly as shown: five hyphens on each side of BEGIN and END, with no added spaces or punctuation. Copy the entire body without adding quotes or `\n` to the ends of lines. Do not paste OpenSSL diagnostic text such as certificate-chain headings, fingerprints, or verification messages.
6. Include the header in the sketch with `#include "Cert_open-meteo.h"`. After Wi-Fi connects and the ESP32 clock has synchronized, configure the client:

    weather.begin(secureClient, 50.741f, 4.0067f, "Europe/Berlin");
    weather.setCACert(rootCA);

Do not call `secureClient.setInsecure()`: it turns off certificate verification. If TLS reports that the certificate format is invalid, check for incorrect PEM boundary hyphens, missing certificate body lines, or extra text copied into the string.

## Set up the forecast in Open-Meteo Docs

Forecast requests are configured in `src/open_meteoapi_config.h`. Edit the `OpenMeteoConfig` values in that file before compiling the sketch. The configuration controls the location, timezone, forecast range, units, optional API selections, and the weather variables included in current, hourly, and daily requests.

Open the [Open-Meteo Weather Forecast API docs](https://open-meteo.com/en/docs) to review the available locations, timezones, units, and weather variables.

1. **Set the location.** Update `LATITUDE` and `LONGITUDE` with decimal coordinates. The default example uses latitude `50.741` and longitude `4.0067`. For locations west of Greenwich, longitude is negative. `ELEVATION` can remain `"auto"` unless a specific elevation is required.
2. **Set the timezone and forecast range.** Update `TIMEZONE`, `TIME_FORMAT`, `HOURLY_GET_COUNT`, `DAILY_GET_COUNT`, and `DAILY_PAST_GET_COUNT` as needed. `HOURLY_GET_COUNT` is limited to 48 by the library. The timezone controls local timestamps and day boundaries in the response.
3. **Set the units and API options.** Update `TEMPERATURE_UNIT`, `WIND_SPEED_UNIT`, and `PRECIPITATION_UNIT` to supported Open-Meteo values. `CELL_SELECTION` and `MODEL` provide additional API request options; leave `MODEL` empty to use the API default.
4. **Select the weather variables.** Set the `enabled` value for entries in `CURRENT_FIELDS`, `HOURLY_FIELDS`, and `DAILY_FIELDS`. The `name` value must match the corresponding variable name in the Open-Meteo API. The selected fields determine both the request and the values populated in the data structures.
5. **Compare the configuration with the API docs.** Use the Open-Meteo docs to verify variable names, supported units, and available options. The generated request uses the values from `open_meteoapi_config.h`; changing selections in the browser does not change the library configuration.

The library only populates fields that are enabled in the configuration and supported by the corresponding data structure. If a variable is disabled, its data structure member remains at its default value.
The API docs list the available hourly and daily variables. To find meanings for `weather_code`, scroll down to **Weather variable documentation → WMO Weather interpretation codes (WW)**. The API returns a number; the table maps it to a description such as `0 = Clear sky`, `3 = Overcast`, `61 = Slight rain`, or `95 = Thunderstorm`. For the complete and current table, use the [WMO weather-code table in the API docs](https://open-meteo.com/en/docs).



## The output from the example sketch looks like this:

    Opening port
    Port open
    HTTPS connection succeeded
    Weather service initialized
    WiFi connected, IP: 192.168.0.145
    Synchronizing time with NTP server...

    Starting current weather request...
    Current weather request returned after 1063 ms
    --- Current weather ---
    Temperature: 7.6 | Relative humidity: 96 | Rain: 0.1 | Snowfall: 0.0 | Weather code: 51 | 

    Showing current weather display
    Time synchronized


    Starting hourly weather request...
    Hourly weather request returned after 1072 ms
    --- Hourly forecast ---
    Time: 2026-12-14T12:00
    Temperature: 7.5 | Relative humidity: 96 | Rain: 0.2 | Snowfall: 0.0 | Weather code: 51 | Cloud cover: 100.0 | Wind speed: 17.3 | Is day: 1 | Soil temperature 0 cm: 7.1 | 
    Time: 2026-12-14T13:00
    Temperature: 7.6 | Relative humidity: 96 | Rain: 0.3 | Snowfall: 0.0 | Weather code: 51 | Cloud cover: 100.0 | Wind speed: 17.6 | Is day: 1 | Soil temperature 0 cm: 7.2 | 
    Time: 2026-12-14T14:00
    Temperature: 7.8 | Relative humidity: 96 | Rain: 0.0 | Snowfall: 0.0 | Weather code: 3 | Cloud cover: 100.0 | Wind speed: 16.9 | Is day: 1 | Soil temperature 0 cm: 7.5 | 
    Time: 2026-12-14T15:00
    Temperature: 8.0 | Relative humidity: 95 | Rain: 0.0 | Snowfall: 0.0 | Weather code: 3 | Cloud cover: 100.0 | Wind speed: 18.0 | Is day: 1 | Soil temperature 0 cm: 7.6 | 
    Time: 2026-12-14T16:00
    Temperature: 8.2 | Relative humidity: 95 | Rain: 0.0 | Snowfall: 0.0 | Weather code: 3 | Cloud cover: 100.0 | Wind speed: 17.6 | Is day: 1 | Soil temperature 0 cm: 7.7 | 
    Time: 2026-12-14T17:00
    Temperature: 8.4 | Relative humidity: 95 | Rain: 0.0 | Snowfall: 0.0 | Weather code: 3 | Cloud cover: 100.0 | Wind speed: 16.6 | Is day: 0 | Soil temperature 0 cm: 7.9 | 

    Showing hourly weather display

    Starting daily weather request...
    Daily weather request returned after 1077 ms
    --- Daily forecast ---
    Date: 2026-12-14
    Weather code: 51 | Temperature maximum: 9.6 | Temperature minimum: 3.5 | Apparent temperature maximum: 7.0 | Apparent temperature minimum: 0.5 | Sunrise: 2026-12-14T08:38 | Sunset: 2026-12-14T16:38 | Rain sum: 0.9 | Snowfall sum: 0.0 | Wind speed maximum: 18.7 | Wind gusts maximum: 33.8 | Wind direction dominant: 223.0 | Moon phase: 0.16 | Moonrise: 2026-12-14T12:00 | 
    Date: 2026-12-15
    Weather code: 3 | Temperature maximum: 10.4 | Temperature minimum: 8.5 | Apparent temperature maximum: 8.0 | Apparent temperature minimum: 5.7 | Sunrise: 2026-12-15T08:39 | Sunset: 2026-12-15T16:38 | Rain sum: 0.0 | Snowfall sum: 0.0 | Wind speed maximum: 18.7 | Wind gusts maximum: 33.1 | Wind direction dominant: 209.0 | Moon phase: 0.19 | Moonrise: 2026-12-15T12:14 | 
    Date: 2026-12-16
    Weather code: 3 | Temperature maximum: 10.1 | Temperature minimum: 6.3 | Apparent temperature maximum: 6.6 | Apparent temperature minimum: 1.8 | Sunrise: 2026-12-16T08:40 | Sunset: 2026-12-16T16:39 | Rain sum: 0.0 | Snowfall sum: 0.0 | Wind speed maximum: 23.2 | Wind gusts maximum: 41.0 | Wind direction dominant: 194.0 | Moon phase: 0.22 | Moonrise: 2026-12-16T12:26 | 

    Showing clock display
    Time: 12:30:54 | Day: Mo | Date: 14-12-2026

    Showing current weather display

    Showing daily weather display

    Showing hourly weather display

    Starting current weather request...
    Current weather request returned after 1060 ms
    --- Current weather ---
    Temperature: 7.6 | Relative humidity: 96 | Rain: 0.1 | Snowfall: 0.0 | Weather code: 51 | 

    Showing clock display

    Showing current weather display

    Showing daily weather display

    Showing hourly weather display

    Showing clock display

    Showing current weather display

    Starting current weather request...
    Current weather request returned after 1066 ms
    --- Current weather ---
    Temperature: 7.6 | Relative humidity: 96 | Rain: 0.1 | Snowfall: 0.0 | Weather code: 51 | 

    Showing daily weather display

    Showing hourly weather display

    Showing clock display

    Showing current weather display

    Showing daily weather display

    ...
