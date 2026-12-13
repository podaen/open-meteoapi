# Open-Meteo ESP32 library

This is a non-blocking library to get the weather data hourly, daily and current, and the time, date and day. The required data can be adapted in the open_meteoapi_config.h header file located in the /src folder. Please use fetching as in the example to avoid overloading the server. For heavily tasks you can choose from [subscription plan](https://open-meteo.com/en/pricing). 

## How to use. 

Config your location, timezone and units in config.h. for more information visit [Open-Meteo Weather Forecast API docs](https://open-meteo.com/en/docs)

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

Enabling the data you want to access in config.h, simply by setting to "true"

    static const VariableOption CURRENT_FIELDS[] = {
        { "temperature_2m", true },
        { "apparent_temperature", false },

Then get the data* in the sketch 
*current, hourly and daily

    const int result = weather.getCurrent(&currentData);
    const int result = weather.getHourly(hourlyData, HOURLY_PRINT_COUNT);
    const int result = weather.getDaily(dailyData, DAILY_PRINT_COUNT);

Then the weather data in your sketch looks like this. 

    currentData.temperature
    hourlyData[i].temperature
    dailyData[i].temperatureMax

## How to install

1. Install [Arduino IDE 2](https://www.arduino.cc/en/software/) and use coding software of you choice (eg Visual Micro, PlatformIO, ...) 
2. install the [arduino ESP core files](https://github.com/espressif/arduino-esp32) 
3. Install the `JsonStreamingParser` dependency from https://github.com/podaen/json-streaming-parser, download and install it as a ZIP library.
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

!!! The forecast can be configured in the `open_meteoapi_config.h` file (`src/open_meteoapi_config.h`). It holds the location, timezone, forecast range, units and the requested variables. The steps below explain how to choose these values with the Open-Meteo docs. !!!

Open the [Open-Meteo Weather Forecast API docs](https://open-meteo.com/en/docs). The page is an interactive request builder: select the location and variables, then review the generated API URL and response preview.

1. **Set the location.** Enter decimal latitude and longitude. The example uses latitude `50.741` and longitude `4.0067`. For locations west of Greenwich, longitude is negative.
2. **Set the timezone.** Choose the timezone for the location, such as `Europe/Berlin`. The API requires a timezone when daily values are requested; it also controls the local timestamps and day boundaries in the response.
3. **Select the variables.** The current library requests a fixed set of variables. To see those fields in the docs response, select:
   - **Daily:** minimum/maximum temperature, apparent minimum/maximum temperature, sunrise, sunset, rain sum, snowfall sum, maximum wind gusts, maximum wind speed, moon phase, dominant wind direction, moonrise, and weather code.
   - **Hourly:** temperature at 2 m, weather code, rain, snowfall, and relative humidity at 2 m.
   - **Current:** temperature at 2 m, weather code, rain, snowfall, and relative humidity at 2 m.
4. **Choose the forecast length.** Daily results are controlled by the count passed to `getDaily()`. For example, `getDaily(daily, 1)` requests one day. Hourly results are controlled by the count passed to `getHourly()`; `getHourly(hourly, 5)` requests five hourly records. The docs have forecast-days and forecast-hours controls for trying these settings in the browser.
5. **Match units.** The library defaults to Celsius, km/h, and mm. The docs use those same defaults. To choose other supported units, use `setTemperatureUnit("fahrenheit")`, `setWindSpeedUnit("mph")`, or `setPrecipitationUnit("inch")` before requesting data.
6. **Check the preview.** Compare the generated API URL and JSON response with your sketch's location, timezone, selected fields, count, and units. The library only parses the fixed variables listed above; selecting additional variables in the docs does not add them to the library structs.

The API docs list the available hourly and daily variables. To find meanings for `weather_code`, scroll down to **Weather variable documentation → WMO Weather interpretation codes (WW)**. The API returns a number; the table maps it to a description such as `0 = Clear sky`, `3 = Overcast`, `61 = Slight rain`, or `95 = Thunderstorm`. For the complete and current table, use the [WMO weather-code table in the API docs](https://open-meteo.com/en/docs).



## The output from the example sketch looks like this:



    Port open<br>
    Connecting....WiFi connected, IP: 192.168.0.145 <br>
    
    Starting current weather request...<br>
    Current weather request returned after 1216 ms<br>
    --- Current weather ---<br>
    Temperature: 4.0 | Relative humidity: 97 | Rain: 0.0 | Snowfall: 0.0 | Weather code: 3 | <br>
    
    Starting hourly request...<br>
    Hourly request returned after 1181 ms<br>
    --- Hourly forecast ---<br>
    Time: 2026-12-12T00:00<br>
    Temperature: 4.0 | Relative humidity: 97 | Rain: 0.1 | Snowfall: 0.0 | Weather code: 51 | Wind speed: 10.4 | <br>
    Time: 2026-12-12T01:00<br>
    Temperature: 4.0 | Relative humidity: 96 | Rain: 0.0 | Snowfall: 0.0 | Weather code: 3 | Wind speed: 11.2 | <br>
    Time: 2026-12-12T02:00<br>
    Temperature: 4.2 | Relative humidity: 95 | Rain: 0.0 | Snowfall: 0.0 | Weather code: 3 | Wind speed: 11.5 | <br>
    Time: 2026-12-12T03:00<br>
    Temperature: 4.8 | Relative humidity: 96 | Rain: 0.2 | Snowfall: 0.0 | Weather code: 51 | Wind speed: 10.1 | <br>
    Time: 2026-12-12T04:00<br>
    Temperature: 4.9 | Relative humidity: 95 | Rain: 0.2 | Snowfall: 0.0 | Weather code: 51 | Wind speed: 12.2 | <br>
    Time: 2026-12-12T05:00<br>
    Temperature: 4.1 | Relative humidity: 94 | Rain: 0.0 | Snowfall: 0.0 | Weather code: 3 | Wind speed: 12.2 | <br>
    
    Starting daily request...<br>
    Daily request returned after 1189 ms<br>
    --- Daily forecast ---<br>
    Date: 2026-12-12<br>
    Weather code: 51 | Temperature maximum: 5.5 | Temperature minimum: 0.4 | Apparent temperature maximum: 1.9 | Apparent temperature minimum: -3.1 | Sunrise: 2026-12-12T08:36 | Sunset: 2026-12-12T16:38 | Rain sum: 0.6 | Snowfall sum: 0.0 | Wind speed maximum: 19.8 | Wind gusts maximum: 34.2 | Wind direction dominant: 222.0 | Moon phase: 0.10 | Moonrise: 2026-12-12T11:23 | <br>
    Date: 2026-12-13<br>
    Weather code: 61 | Temperature maximum: 8.7 | Temperature minimum: 4.5 | Apparent temperature maximum: 5.6 | Apparent temperature minimum: 0.5 | Sunrise: 2026-12-13T08:37 | Sunset: 2026-12-13T16:38 | Rain sum: 3.8 | Snowfall sum: 0.0 | Wind speed maximum: 21.6 | Wind gusts maximum: 38.2 | Wind direction dominant: 247.0 | Moon phase: 0.13 | Moonrise: 2026-12-13T11:44 | <br>
    Date: 2026-12-14<br>
    Weather code: 3 | Temperature maximum: 10.1 | Temperature minimum: 4.4 | Apparent temperature maximum: 7.2 | Apparent temperature minimum: 1.4 | Sunrise: 2026-12-14T08:38 | Sunset: 2026-12-14T16:38 | Rain sum: 0.0 | Snowfall sum: 0.0 | Wind speed maximum: 18.6 | Wind gusts maximum: 34.6 | Wind direction dominant: 222.0 | Moon phase: 0.16 | Moonrise: 2026-12-14T12:00 | <br>
    
    Starting current weather request...<br>
    Current weather request returned after 1168 ms<br>
    --- Current weather ---<br>
    Temperature: 4.0 | Relative humidity: 97 | Rain: 0.0 | Snowfall: 0.0 | Weather code: 3 | <br>
