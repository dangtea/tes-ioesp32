#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>


/* =========================================================
   WIFI
   ========================================================= */

const char* WIFI_SSID =
    "penta2";

const char* WIFI_PASSWORD =
    "angka1234";


/* =========================================================
   THINGSPEAK
   ========================================================= */

const char* CHANNEL_ID =
    "3078662";


const char* READ_API_KEY =
    "362TSVEOMDMY1NO9";


const char* WRITE_API_KEY =
    "1D6W9J6160M6STY3";


/* =========================================================
   GPIO
   ========================================================= */

const uint8_t controlPins[] = {

    4,
    5,
    12,
    13,
    14,
    15,
    16,
    17,

    18,
    19,
    21,
    22,
    23,
    25,
    26,
    27,

    32,
    33

};


const uint8_t PIN_COUNT =
    sizeof(controlPins) /
    sizeof(controlPins[0]);


/* =========================================================
   TIMING
   ========================================================= */

/*
   Free ThingSpeak:

   minimum write interval ≈ 15 detik.

   Kita beri sedikit margin.
*/

const unsigned long READ_INTERVAL =
    5000;


const unsigned long WRITE_INTERVAL =
    16000;


unsigned long lastRead =
    0;


unsigned long lastWrite =
    0;


/* =========================================================
   COMMAND STATE
   ========================================================= */

long lastCommandID =
    -1;


/* =========================================================
   WIFI
   ========================================================= */

void connectWiFi()
{

    if (
        WiFi.status() ==
        WL_CONNECTED
    ) {

        return;

    }


    Serial.print(
        "Connecting WiFi"
    );


    WiFi.begin(
        WIFI_SSID,
        WIFI_PASSWORD
    );


    unsigned long start =
        millis();


    while (
        WiFi.status() !=
        WL_CONNECTED
    ) {

        delay(500);

        Serial.print(".");


        if (
            millis() - start >
            20000
        ) {

            Serial.println();

            Serial.println(
                "WiFi timeout"
            );

            return;

        }

    }


    Serial.println();

    Serial.println(
        "WiFi connected"
    );


    Serial.print(
        "IP: "
    );


    Serial.println(
        WiFi.localIP()
    );

}


/* =========================================================
   SETUP
   ========================================================= */

void setup()
{

    Serial.begin(
        115200
    );


    delay(1000);


    Serial.println();

    Serial.println(
        "================================"
    );

    Serial.println(
        "ESP32 SMART HOME"
    );

    Serial.println(
        "18 GPIO / 8 THINGSPEAK FIELDS"
    );

    Serial.println(
        "================================"
    );


    /*
       GPIO initialization
    */

    for (
        uint8_t i = 0;
        i < PIN_COUNT;
        i++
    ) {

        pinMode(
            controlPins[i],
            OUTPUT
        );


        digitalWrite(
            controlPins[i],
            LOW
        );

    }


    connectWiFi();

}


/* =========================================================
   LOOP
   ========================================================= */

void loop()
{

    if (
        WiFi.status() !=
        WL_CONNECTED
    ) {

        connectWiFi();

        delay(1000);

        return;

    }


    if (
        millis() - lastRead >=
        READ_INTERVAL
    ) {

        lastRead =
            millis();


        readThingSpeak();

    }

}


/* =========================================================
   READ THINGSPEAK
   ========================================================= */

void readThingSpeak()
{

    HTTPClient http;


    String url =
        "https://api.thingspeak.com/channels/" +
        String(CHANNEL_ID) +
        "/feeds.json?api_key=" +
        String(READ_API_KEY) +
        "&results=1";


    Serial.println();

    Serial.println(
        "Reading ThingSpeak..."
    );


    http.begin(url);


    http.setTimeout(
        10000
    );


    int httpCode =
        http.GET();


    if (
        httpCode <= 0
    ) {

        Serial.print(
            "GET failed: "
        );


        Serial.println(
            http.errorToString(
                httpCode
            )
        );


        http.end();

        return;

    }


    Serial.print(
        "HTTP: "
    );


    Serial.println(
        httpCode
    );


    String payload =
        http.getString();


    http.end();


    if (
        httpCode != 200
    ) {

        Serial.println(
            payload
        );

        return;

    }


    /*
       JSON document
    */

    DynamicJsonDocument doc(
        4096
    );


    DeserializationError error =
        deserializeJson(
            doc,
            payload
        );


    if (error) {

        Serial.print(
            "JSON error: "
        );


        Serial.println(
            error.c_str()
        );


        return;

    }


    JsonArray feeds =
        doc["feeds"];


    if (
        feeds.size() == 0
    ) {

        Serial.println(
            "No feed"
        );

        return;

    }


    JsonObject feed =
        feeds[0];


    /*
       Command
    */

    long commandField1 =
        getLongField(
            feed,
            "field1"
        );


    long commandField2 =
        getLongField(
            feed,
            "field2"
        );


    long commandField3 =
        getLongField(
            feed,
            "field3"
        );


    long commandID =
        getLongField(
            feed,
            "field7"
        );


    /*
       Status lama
    */

    long oldStatus1 =
        getLongField(
            feed,
            "field4"
        );


    long oldStatus2 =
        getLongField(
            feed,
            "field5"
        );


    long oldStatus3 =
        getLongField(
            feed,
            "field6"
        );


    Serial.println(
        "------------------------------"
    );


    Serial.print(
        "Command 1: "
    );

    Serial.println(
        commandField1
    );


    Serial.print(
        "Command 2: "
    );

    Serial.println(
        commandField2
    );


    Serial.print(
        "Command 3: "
    );

    Serial.println(
        commandField3
    );


    Serial.print(
        "Command ID: "
    );

    Serial.println(
        commandID
    );


    Serial.print(
        "Last status: "
    );

    Serial.print(
        oldStatus1
    );

    Serial.print(
        ", "
    );

    Serial.print(
        oldStatus2
    );

    Serial.print(
        ", "
    );

    Serial.println(
        oldStatus3
    );


    /*
       Jika command ID baru,
       jalankan GPIO.
    */

    if (
        commandID !=
        lastCommandID
    ) {

        Serial.println(
            "NEW COMMAND!"
        );


        applyCommand(
            commandField1,
            commandField2,
            commandField3
        );


        lastCommandID =
            commandID;


        /*
           Kirim status aktual + ACK.
        */

        writeStatus(
            commandField1,
            commandField2,
            commandField3,
            commandID
        );

    }

}


/* =========================================================
   GET JSON FIELD
   ========================================================= */

long getLongField(
    JsonObject feed,
    const char* name
)
{

    if (
        feed[name].isNull()
    ) {

        return 0;

    }


    return feed[name].as<long>();

}


/* =========================================================
   APPLY COMMAND
   ========================================================= */

void applyCommand(
    uint32_t field1,
    uint32_t field2,
    uint32_t field3
)
{

    Serial.println(
        "Applying GPIO..."
    );


    for (
        uint8_t index = 0;
        index < PIN_COUNT;
        index++
    ) {

        bool state =
            false;


        /*
           GPIO 4-17
        */

        if (
            index < 8
        ) {

            state =
                (
                    field1 &
                    (1UL << index)
                ) != 0;

        }


        /*
           GPIO 18-27
        */

        else if (
            index < 16
        ) {

            uint8_t bit =
                index - 8;


            state =
                (
                    field2 &
                    (1UL << bit)
                ) != 0;

        }


        /*
           GPIO 32-33
        */

        else {

            uint8_t bit =
                index - 16;


            state =
                (
                    field3 &
                    (1UL << bit)
                ) != 0;

        }


        digitalWrite(
            controlPins[index],
            state
                ? HIGH
                : LOW
        );


        Serial.print(
            "GPIO "
        );

        Serial.print(
            controlPins[index]
        );

        Serial.print(
            " = "
        );

        Serial.println(
            state
                ? "ON"
                : "OFF"
        );

    }

}


/* =========================================================
   READ ACTUAL GPIO
   ========================================================= */

void createActualStatus(
    uint32_t &field1,
    uint32_t &field2,
    uint32_t &field3
)
{

    field1 =
        0;


    field2 =
        0;


    field3 =
        0;


    for (
        uint8_t index = 0;
        index < PIN_COUNT;
        index++
    ) {

        int value =
            digitalRead(
                controlPins[index]
            );


        if (
            value != HIGH
        ) {

            continue;

        }


        if (
            index < 8
        ) {

            field1 |=
                (1UL << index);

        }

        else if (
            index < 16
        ) {

            field2 |=
                (1UL << (index - 8));

        }

        else {

            field3 |=
                (1UL << (index - 16));

        }

    }

}


/* =========================================================
   WRITE STATUS
   ========================================================= */

void writeStatus(
    uint32_t command1,
    uint32_t command2,
    uint32_t command3,
    long commandID
)
{

    /*
       Hormati interval write ThingSpeak.
    */

    unsigned long elapsed =
        millis() - lastWrite;


    if (
        lastWrite != 0 &&
        elapsed <
        WRITE_INTERVAL
    ) {

        unsigned long waitTime =
            WRITE_INTERVAL -
            elapsed;


        Serial.print(
            "Waiting before ThingSpeak write: "
        );


        Serial.print(
            waitTime
        );


        Serial.println(
            " ms"
        );


        delay(
            waitTime
        );

    }


    /*
       Baca GPIO aktual.
    */

    uint32_t status1;
    uint32_t status2;
    uint32_t status3;


    createActualStatus(
        status1,
        status2,
        status3
    );


    Serial.println();

    Serial.println(
        "Writing STATUS..."
    );


    Serial.print(
        "Status 1: "
    );

    Serial.println(
        status1
    );


    Serial.print(
        "Status 2: "
    );

    Serial.println(
        status2
    );


    Serial.print(
        "Status 3: "
    );

    Serial.println(
        status3
    );


    Serial.print(
        "ACK: "
    );

    Serial.println(
        commandID
    );


    HTTPClient http;


    String url =
        "https://api.thingspeak.com/update";


    /*
       Gunakan POST agar URL tidak membawa API key.
    */

    http.begin(url);


    http.addHeader(
        "Content-Type",
        "application/x-www-form-urlencoded"
    );


    String body =
        "api_key=" +
        String(WRITE_API_KEY) +

        "&field1=" +
        String(command1) +

        "&field2=" +
        String(command2) +

        "&field3=" +
        String(command3) +

        "&field4=" +
        String(status1) +

        "&field5=" +
        String(status2) +

        "&field6=" +
        String(status3) +

        "&field7=" +
        String(commandID) +

        "&field8=" +
        String(commandID);


    int httpCode =
        http.POST(
            body
        );


    Serial.print(
        "ThingSpeak POST: "
    );

    Serial.println(
        httpCode
    );


    if (
        httpCode > 0
    ) {

        String response =
            http.getString();


        Serial.print(
            "Response: "
        );


        Serial.println(
            response
        );

    }


    http.end();


    lastWrite =
        millis();

}