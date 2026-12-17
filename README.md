<<<<<<< HEAD
# Open-Meteo ESP32 library

This is a non-blocking library to get the weather data hourly, daily, current, time, date and day. The required data can be adapted in the open_meteoapi_config.h header file located in the /src folder. if you want to keep updates and keep your settings, copy the header "open_meteoapi_config.h" to your project folder and rename it to "open_meteoapi_custom_config.h".

The library scheduls the data for you. You only have to make your display layout and the data will be updated.

For heavily tasks you can choose from [subscription plan](https://open-meteo.com/en/pricing) and adapt the config. 

## How to use. 

In short Call updateWeatherData(true, false, false); and after PlotCurrentWeatherAndTime();


1.  To make your personal configuration, Copy [open_meteoapi_config.h](https://github.com/podaen/open-meteoapi/blob/master/src/open_meteoapi_config.h) to YOUR PROJECT FOLDER and rename it to open_meteoapi_custom_config.h 

2.  Remove those lines from custom configuration file in your project folder

        #pragma once
        #ifndef OPEN_METEOAPI_CONFIG_H
        #define OPEN_METEOAPI_CONFIG_H

        #if defined(__has_include)
        #if __has_include("open_meteoapi_custom_config.h")
        #include "open_meteoapi_custom_config.h"
        #define OPEN_METEOAPI_CUSTOM_CONFIG_USED
        #endif
        #endif

        //code

        #endif // OPEN_METEOAPI_CUSTOM_CONFIG_USED
        #endif // OPEN_METEOAPI_CONFIG_H

3.  Replace with
        
        #pragma once
        #ifndef OPEN_METEOAPI_CUSTOM_CONFIG_H
        #define OPEN_METEOAPI_CUSTOM_CONFIG_H
        #include <stdint.h>

        //code

        #endif // OPEN_METEOAPI_CUSTOM_CONFIG_H

4.  Uncomment this line in your sketch

        //#define CUSTOMCONFIG;//To keep updates and custom configuration

5.  Change your location, timezone and units in your open_meteoapi_custom_config.h. 
for more information visit about unit and location go to [Open-Meteo Weather Forecast API docs](https://open-meteo.com/en/docs)

        #pragma once
        #ifndef OPEN_METEOAPI_CUSTOM_CONFIG_H
        #define OPEN_METEOAPI_CUSTOM_CONFIG_H
        #include <stdint.h>

        namespace OpenMeteoConfig {
        // Location
        static const float LATITUDE = 50.741f;
        static const float LONGITUDE = 4.0067f;
        static const char* const ELEVATION = "auto";

        // Time and forecast range
        static const char* const TIMEZONE = "Europe/Berlin";
        static const char* const TIME_FORMAT = "iso8601";
        static const uint8_t HOURLY_GET_COUNT = 8   //Download Hourly weather (max 48)
        static const uint8_t DAILY_GET_COUNT = 3    //Download daiy forcast
        static const uint8_t PAST_DAYS = 0;

        // Units and optional API selections
        static const char* const TEMPERATURE_UNIT = "celsius";
        static const char* const WIND_SPEED_UNIT = "kmh";
        static const char* const PRECIPITATION_UNIT = "mm";
        static const char* const CELL_SELECTION = "land";
        static const char* const MODEL = "";

 6. To sync time, scroll down and adjust your location (see at the end of the config.h)

        namespace OpenMeteoAppConfig {

        // Device clock settings. Not Open-Meteo API configuration.
        static const char* const NTP_SERVER = "pool.ntp.org";
        static const char* const TZ_INFO = "CET-1CEST,M3.5.0,M10.5.0/3";
        static const uint32_t TIME_SYNC_INTERVAL_MS = 86400000UL;

7.  Enabling the data you want to access by setting the fields to "true", this is done in this library (not the open-meteo website)

        static const VariableOption CURRENT_FIELDS[] = {
            { "temperature_2m", +true@@ },
            { "apparent_temperature", +false@@ },

8.  Enter your personal wifi creditentials in sketch

        /*Wi-Fi*/
        const char* WIFI_SSID = "YOUR_SSID";//YOUR_SSID
        const char* WIFI_PASS = "YOUR_PASSWORD";//YOUR_PASSWORD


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
4. Put the following declaration in that header and replace the instruction line with every base64 text line from the downloaded file:



        #pragma once <br>
        #ifndef CERT_H <br>
        #define CERT_H <br>
        
        // EXAMPLE PLACEHOLDER ONLY - not a valid certificate (same length as the real one). <br>
        // Replace with the real PEM from https://letsencrypt.org/ca/certificates/ <br>
        // ISRG Root X1 is valid until 2035-06-04. <br>
        
        static const char rootCA[] = R"PEM( <br>
        -----BEGIN CERTIFICATE----- <br>
        Q7xLm2VpZk9aTn4bAq2Ws3Ed4Rf5Tg6HCv2Bn3Mq4We5Rt6YLp0Oi9Ku8Jy7Hn6B
        wE5rYt8uIo3PsD1fy7Uj8Ik9Ol0Pp1Zxu7Io8Pa9Sd0Fg1HjGt5Vf4Cr3Dx2Sz1A
        Gh6Jk0LzXc/VbN+mCv2Bn3Mq4We5Rt6YKl2Zx3Cv4Bn5Mm+/Q7xLm2VpZk9aTn4b
        Aq2Ws3Ed4Rf5Tg6Hu7Io8Pa9Sd0Fg1HjLp0Oi9Ku8Jy7Hn6BwE5rYt8uIo3PsD1f
        y7Uj8Ik9Ol0Pp1ZxKl2Zx3Cv4Bn5Mm+/Gt5Vf4Cr3Dx2Sz1AGh6Jk0LzXc/VbN+m
        Cv2Bn3Mq4We5Rt6YLp0Oi9Ku8Jy7Hn6BQ7xLm2VpZk9aTn4bAq2Ws3Ed4Rf5Tg6H
        u7Io8Pa9Sd0Fg1HjGt5Vf4Cr3Dx2Sz1AwE5rYt8uIo3PsD1fCv2Bn3Mq4We5Rt6Y
        Kl2Zx3Cv4Bn5Mm+/Q7xLm2VpZk9aTn4bGh6Jk0LzXc/VbN+mLp0Oi9Ku8Jy7Hn6B
        Lp0Oi9Ku8Jy7Hn6BwE5rYt8uIo3PsD1fAq2Ws3Ed4Rf5Tg6Hu7Io8Pa9Sd0Fg1Hj
        Gt5Vf4Cr3Dx2Sz1AGh6Jk0LzXc/VbN+my7Uj8Ik9Ol0Pp1ZxKl2Zx3Cv4Bn5Mm+/
        Q7xLm2VpZk9aTn4bwE5rYt8uIo3PsD1fy7Uj8Ik9Ol0Pp1ZxKl2Zx3Cv4Bn5Mm+/
        wE5rYt8uIo3PsD1fGh6Jk0LzXc/VbN+mCv2Bn3Mq4We5Rt6YLp0Oi9Ku8Jy7Hn6B
        Gh6Jk0LzXc/VbN+mAq2Ws3Ed4Rf5Tg6Hu7Io8Pa9Sd0Fg1HjGt5Vf4Cr3Dx2Sz1A
        y7Uj8Ik9Ol0Pp1ZxCv2Bn3Mq4We5Rt6YQ7xLm2VpZk9aTn4bAq2Ws3Ed4Rf5Tg6H
        Cv2Bn3Mq4We5Rt6Yu7Io8Pa9Sd0Fg1HjwE5rYt8uIo3PsD1fGh6Jk0LzXc/VbN+m
        Kl2Zx3Cv4Bn5Mm+/Lp0Oi9Ku8Jy7Hn6By7Uj8Ik9Ol0Pp1ZxGt5Vf4Cr3Dx2Sz1A
        Q7xLm2VpZk9aTn4bAq2Ws3Ed4Rf5Tg6Hu7Io8Pa9Sd0Fg1HjGt5Vf4Cr3Dx2Sz1A
        Gh6Jk0LzXc/VbN+mCv2Bn3Mq4We5Rt6YKl2Zx3Cv4Bn5Mm+/Lp0Oi9Ku8Jy7Hn6B
        wE5rYt8uIo3PsD1fy7Uj8Ik9Ol0Pp1ZxCv2Bn3Mq4We5Rt6YGt5Vf4Cr3Dx2Sz1A
        Aq2Ws3Ed4Rf5Tg6HQ7xLm2VpZk9aTn4bGh6Jk0LzXc/VbN+mLp0Oi9Ku8Jy7Hn6B
        Cv2Bn3Mq4We5Rt6Yy7Uj8Ik9Ol0Pp1ZxKl2Zx3Cv4Bn5Mm+/Q7xLm2VpZk9aTn4b
        u7Io8Pa9Sd0Fg1HjLp0Oi9Ku8Jy7Hn6BAq2Ws3Ed4Rf5Tg6HwE5rYt8uIo3PsD1f
        Kl2Zx3Cv4Bn5Mm+/Gt5Vf4Cr3Dx2Sz1AGh6Jk0LzXc/VbN+mAq2Ws3Ed4Rf5Tg6H
        Lp0Oi9Ku8Jy7Hn6BQ7xLm2VpZk9aTn4by7Uj8Ik9Ol0Pp1ZxKl2Zx3Cv4Bn5Mm+=a <br>
        -----END CERTIFICATE----- <br>
        )PEM";
        
        #endif



!!! Don't use this certificate in production. It is only an example placeholder with the same length as the real certificate. !!!

5. Keep the PEM boundary lines exactly as shown: five hyphens on each side of BEGIN and END, with no added spaces or punctuation. Copy the entire body without adding quotes or `\n` to the ends of lines. Do not paste OpenSSL diagnostic text such as certificate-chain headings, fingerprints, or verification messages.
6. Include the header in the sketch with `#include "Cert_open-meteo.h"`. After Wi-Fi connects and the ESP32 clock has synchronized, configure the client:

    weather.begin(secureClient, 50.741f, 4.0067f, "Europe/Berlin");
    weather.setCACert(rootCA);

Do not call `secureClient.setInsecure()`: it turns off certificate verification. If TLS reports that the certificate format is invalid, check for incorrect PEM boundary hyphens, missing certificate body lines, or extra text copied into the string.

## Set up the forecast in Open-Meteo Docs

Forecast requests are configured in `src/open_meteoapi_config.h`. Edit the `OpenMeteoConfig` values in that file before compiling the sketch. The configuration controls the location, timezone, forecast range, units, optional API selections, and the weather variables included in current, hourly, and daily requests.

Open the [Open-Meteo Weather Forecast API docs](https://open-meteo.com/en/docs) to review the available locations, timezones, units, and weather variables.

1. **Set the location.** Update `LATITUDE` and `LONGITUDE` with decimal coordinates. The default example uses latitude `50.741` and longitude `4.0067`. For locations west of Greenwich, longitude is negative. `ELEVATION` can remain `"auto"` unless a specific elevation is required.
2. **Set the timezone and forecast range.** Update `TIMEZONE`, `TIME_FORMAT`, `FORECAST_DAYS`, `PAST_DAYS`, and `HOURLY_COUNT` as needed. `HOURLY_COUNT` is limited to 48 by the library. The timezone controls local timestamps and day boundaries in the response.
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
=======
# Open-Meteo ESP32 library

This is a non-blocking library to get the weather data hourly, daily, current, time, date and day. The required data can be adapted in the open_meteoapi_config.h header file located in the /src folder. if you want to keep updates and keep your settings, copy the header "open_meteoapi_config.h" to your project folder and rename it to "open_meteoapi_custom_config.h".

The library scheduls the data for you. You only have to make your display layout and the data will be updated.

For heavily tasks you can choose from [subscription plan](https://open-meteo.com/en/pricing) and adapt the config. 

## How to use. 

In short Update 
    
    timeData.updateTimeSync();
    weatherData.updateAllWeatherData(false, true, true);
    
and use the example to get your data

To keep updates make your personal configuration Copy open_meteoapi_config.h to YOUR PROJECT FOLDER and rename it to open_meteoapi_custom_config.h 

Remove those lines in your custom configuration file

    #ifdef CUSTOMCONFIG
    #include "open_meteoapi_custom_config.h"
    #else

    #endif

Uncomment this line in your sketch

    //#define CUSTOMCONFIG;//To keep updates and custom configuration

Change your location, timezone and units in your open_meteoapi_custom_config.h. 
for more information visit about unit and location go to [Open-Meteo Weather Forecast API docs](https://open-meteo.com/en/docs)

    #pragma once

    namespace OpenMeteoConfig {
    // Location
    static const float LATITUDE = 50.741f;
    static const float LONGITUDE = 4.0067f;
    static const char* const ELEVATION = "auto";

    // Time and forecast range
    static const char* const TIMEZONE = "Europe/Berlin";
    static const char* const TIME_FORMAT = "iso8601";
    static const uint8_t FORECAST_DAYS = 7;
    static const uint8_t PAST_DAYS = 0;
    static const uint8_t HOURLY_COUNT = 12;   // max 48

    // Units and optional API selections
    static const char* const TEMPERATURE_UNIT = "celsius";
    static const char* const WIND_SPEED_UNIT = "kmh";
    static const char* const PRECIPITATION_UNIT = "mm";
    static const char* const CELL_SELECTION = "land";
    static const char* const MODEL = "";

and to sync time adjust your location

    namespace OpenMeteoAppConfig {

    // Device clock settings. Not Open-Meteo API configuration.
    static const char* const NTP_SERVER = "pool.ntp.org";
    static const char* const TZ_INFO = "CET-1CEST,M3.5.0,M10.5.0/3";
    static const uint32_t TIME_SYNC_INTERVAL_MS = 86400000UL;

Enabling the data you want to access in config.h, simply by setting to "true"

    static const VariableOption CURRENT_FIELDS[] = {
        { "temperature_2m", true },
        { "apparent_temperature", false },

Enter your personal wifi creditentials in sketch

    /*Wi-Fi*/
    const char* WIFI_SSID = "YOUR_SSID";//YOUR_SSID
    const char* WIFI_PASS = "YOUR_PASSWORD";//YOUR_PASSWORD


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
4. Put the following declaration in that header and replace the instruction line with every base64 text line from the downloaded file:



        #pragma once <br>
        #ifndef CERT_H <br>
        #define CERT_H <br>
        
        // EXAMPLE PLACEHOLDER ONLY - not a valid certificate (same length as the real one). <br>
        // Replace with the real PEM from https://letsencrypt.org/ca/certificates/ <br>
        // ISRG Root X1 is valid until 2035-06-04. <br>
        
        static const char rootCA[] = R"PEM( <br>
        -----BEGIN CERTIFICATE----- <br>
        Q7xLm2VpZk9aTn4bAq2Ws3Ed4Rf5Tg6HCv2Bn3Mq4We5Rt6YLp0Oi9Ku8Jy7Hn6B
        wE5rYt8uIo3PsD1fy7Uj8Ik9Ol0Pp1Zxu7Io8Pa9Sd0Fg1HjGt5Vf4Cr3Dx2Sz1A
        Gh6Jk0LzXc/VbN+mCv2Bn3Mq4We5Rt6YKl2Zx3Cv4Bn5Mm+/Q7xLm2VpZk9aTn4b
        Aq2Ws3Ed4Rf5Tg6Hu7Io8Pa9Sd0Fg1HjLp0Oi9Ku8Jy7Hn6BwE5rYt8uIo3PsD1f
        y7Uj8Ik9Ol0Pp1ZxKl2Zx3Cv4Bn5Mm+/Gt5Vf4Cr3Dx2Sz1AGh6Jk0LzXc/VbN+m
        Cv2Bn3Mq4We5Rt6YLp0Oi9Ku8Jy7Hn6BQ7xLm2VpZk9aTn4bAq2Ws3Ed4Rf5Tg6H
        u7Io8Pa9Sd0Fg1HjGt5Vf4Cr3Dx2Sz1AwE5rYt8uIo3PsD1fCv2Bn3Mq4We5Rt6Y
        Kl2Zx3Cv4Bn5Mm+/Q7xLm2VpZk9aTn4bGh6Jk0LzXc/VbN+mLp0Oi9Ku8Jy7Hn6B
        Lp0Oi9Ku8Jy7Hn6BwE5rYt8uIo3PsD1fAq2Ws3Ed4Rf5Tg6Hu7Io8Pa9Sd0Fg1Hj
        Gt5Vf4Cr3Dx2Sz1AGh6Jk0LzXc/VbN+my7Uj8Ik9Ol0Pp1ZxKl2Zx3Cv4Bn5Mm+/
        Q7xLm2VpZk9aTn4bwE5rYt8uIo3PsD1fy7Uj8Ik9Ol0Pp1ZxKl2Zx3Cv4Bn5Mm+/
        wE5rYt8uIo3PsD1fGh6Jk0LzXc/VbN+mCv2Bn3Mq4We5Rt6YLp0Oi9Ku8Jy7Hn6B
        Gh6Jk0LzXc/VbN+mAq2Ws3Ed4Rf5Tg6Hu7Io8Pa9Sd0Fg1HjGt5Vf4Cr3Dx2Sz1A
        y7Uj8Ik9Ol0Pp1ZxCv2Bn3Mq4We5Rt6YQ7xLm2VpZk9aTn4bAq2Ws3Ed4Rf5Tg6H
        Cv2Bn3Mq4We5Rt6Yu7Io8Pa9Sd0Fg1HjwE5rYt8uIo3PsD1fGh6Jk0LzXc/VbN+m
        Kl2Zx3Cv4Bn5Mm+/Lp0Oi9Ku8Jy7Hn6By7Uj8Ik9Ol0Pp1ZxGt5Vf4Cr3Dx2Sz1A
        Q7xLm2VpZk9aTn4bAq2Ws3Ed4Rf5Tg6Hu7Io8Pa9Sd0Fg1HjGt5Vf4Cr3Dx2Sz1A
        Gh6Jk0LzXc/VbN+mCv2Bn3Mq4We5Rt6YKl2Zx3Cv4Bn5Mm+/Lp0Oi9Ku8Jy7Hn6B
        wE5rYt8uIo3PsD1fy7Uj8Ik9Ol0Pp1ZxCv2Bn3Mq4We5Rt6YGt5Vf4Cr3Dx2Sz1A
        Aq2Ws3Ed4Rf5Tg6HQ7xLm2VpZk9aTn4bGh6Jk0LzXc/VbN+mLp0Oi9Ku8Jy7Hn6B
        Cv2Bn3Mq4We5Rt6Yy7Uj8Ik9Ol0Pp1ZxKl2Zx3Cv4Bn5Mm+/Q7xLm2VpZk9aTn4b
        u7Io8Pa9Sd0Fg1HjLp0Oi9Ku8Jy7Hn6BAq2Ws3Ed4Rf5Tg6HwE5rYt8uIo3PsD1f
        Kl2Zx3Cv4Bn5Mm+/Gt5Vf4Cr3Dx2Sz1AGh6Jk0LzXc/VbN+mAq2Ws3Ed4Rf5Tg6H
        Lp0Oi9Ku8Jy7Hn6BQ7xLm2VpZk9aTn4by7Uj8Ik9Ol0Pp1ZxKl2Zx3Cv4Bn5Mm+=a <br>
        -----END CERTIFICATE----- <br>
        )PEM";
        
        #endif



!!! Don't use this certificate in production. It is only an example placeholder with the same length as the real certificate. !!!

5. Keep the PEM boundary lines exactly as shown: five hyphens on each side of BEGIN and END, with no added spaces or punctuation. Copy the entire body without adding quotes or `\n` to the ends of lines. Do not paste OpenSSL diagnostic text such as certificate-chain headings, fingerprints, or verification messages.
6. Include the header in the sketch with `#include "Cert_open-meteo.h"`. After Wi-Fi connects and the ESP32 clock has synchronized, configure the client:

    weather.begin(secureClient, 50.741f, 4.0067f, "Europe/Berlin");
    weather.setCACert(rootCA);

Do not call `secureClient.setInsecure()`: it turns off certificate verification. If TLS reports that the certificate format is invalid, check for incorrect PEM boundary hyphens, missing certificate body lines, or extra text copied into the string.

## Set up the forecast in Open-Meteo Docs

Forecast requests are configured in `src/open_meteoapi_config.h`. Edit the `OpenMeteoConfig` values in that file before compiling the sketch. The configuration controls the location, timezone, forecast range, units, optional API selections, and the weather variables included in current, hourly, and daily requests.

Open the [Open-Meteo Weather Forecast API docs](https://open-meteo.com/en/docs) to review the available locations, timezones, units, and weather variables.

1. **Set the location.** Update `LATITUDE` and `LONGITUDE` with decimal coordinates. The default example uses latitude `50.741` and longitude `4.0067`. For locations west of Greenwich, longitude is negative. `ELEVATION` can remain `"auto"` unless a specific elevation is required.
2. **Set the timezone and forecast range.** Update `TIMEZONE`, `TIME_FORMAT`, `FORECAST_DAYS`, `PAST_DAYS`, and `HOURLY_COUNT` as needed. `HOURLY_COUNT` is limited to 48 by the library. The timezone controls local timestamps and day boundaries in the response.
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
>>>>>>> 35b3738d51840c25fce12552815c60f8333fe741
