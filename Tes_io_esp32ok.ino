#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>


/* =========================================================
   WIFI
   ========================================================= */

const char* WIFI_SSID =
    "Yi Sun-Shin";

const char* WIFI_PASSWORD =
    "azaz123123";


/* =========================================================
   THINGSPEAK
   ========================================================= */

const char* CHANNEL_ID =
    "3078662";

const char* READ_API_KEY =
    "362TSVEOMDMY1NO9";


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
   Baca ThingSpeak setiap 5 detik.
*/

const unsigned long READ_INTERVAL =
    5000;

unsigned long lastRead =
    0;


/* =========================================================
   LAST COMMAND
   ========================================================= */

/*
   Kita tidak lagi memakai Field 7.
   Command baru ditentukan dari perubahan
   Field 1, Field 2, atau Field 3.
*/

uint32_t lastCommand1 = 0;
uint32_t lastCommand2 = 0;
uint32_t lastCommand3 = 0;


/*
   Menandakan apakah ESP32 sudah pernah
   mendapatkan command pertama.
*/

bool hasCommand =
    false;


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
        "18 GPIO / BITMASK FIELD 1-3"
    );

    Serial.println(
        "================================"
    );


    /*
       Inisialisasi semua GPIO.
       Kondisi awal LOW.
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


    Serial.println(
        "GPIO initialized LOW"
    );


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
       JSON
    */

    DynamicJsonDocument doc(
        4096
    );


    DeserializationError error =
        deserializeJson(
            doc,
            payload
        );


    if (
        error
    ) {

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
       ======================================================
       AMBIL FIELD 1
       ======================================================
    */

    uint32_t commandField1 =
        getLongField(
            feed,
            "field1"
        );


    /*
       ======================================================
       AMBIL FIELD 2
       ======================================================
    */

    uint32_t commandField2 =
        getLongField(
            feed,
            "field2"
        );


    /*
       ======================================================
       AMBIL FIELD 3
       ======================================================
    */

    uint32_t commandField3 =
        getLongField(
            feed,
            "field3"
        );


    /*
       Batasi nilai.
    */

    commandField1 =
        constrain(
            commandField1,
            0,
            255
        );


    commandField2 =
        constrain(
            commandField2,
            0,
            255
        );


    commandField3 =
        constrain(
            commandField3,
            0,
            3
        );


    /*
       Tampilkan command.
    */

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


    /*
       ======================================================
       CEK COMMAND BARU
       ======================================================

       Tidak memakai Field 7.

       Jika salah satu Field 1-3 berubah,
       langsung jalankan GPIO.
    */

    bool commandChanged =
        !hasCommand ||
        commandField1 != lastCommand1 ||
        commandField2 != lastCommand2 ||
        commandField3 != lastCommand3;


    if (
        commandChanged
    ) {

        Serial.println();

        Serial.println(
            "NEW COMMAND!"
        );


        applyCommand(
            commandField1,
            commandField2,
            commandField3
        );


        /*
           Simpan command terakhir.
        */

        lastCommand1 =
            commandField1;


        lastCommand2 =
            commandField2;


        lastCommand3 =
            commandField3;


        hasCommand =
            true;

    }

    else {

        Serial.println(
            "Command unchanged"
        );

    }


    Serial.print(
        "Current command: "
    );

    Serial.print(
        lastCommand1
    );

    Serial.print(
        ", "
    );

    Serial.print(
        lastCommand2
    );

    Serial.print(
        ", "
    );

    Serial.println(
        lastCommand3
    );

}


/* =========================================================
   GET FIELD
   ========================================================= */

uint32_t getLongField(
    JsonObject feed,
    const char* name
)
{

    if (
        feed[name].isNull()
    ) {

        return 0;

    }


    return feed[name].as<uint32_t>();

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

    Serial.println();

    Serial.println(
        "Applying GPIO..."
    );


    /*
       ======================================================
       FIELD 1
       ======================================================

       bit 0 -> GPIO 4
       bit 1 -> GPIO 5
       bit 2 -> GPIO 12
       bit 3 -> GPIO 13
       bit 4 -> GPIO 14
       bit 5 -> GPIO 15
       bit 6 -> GPIO 16
       bit 7 -> GPIO 17
    */

    for (
        uint8_t index = 0;
        index < 8;
        index++
    ) {

        bool state =
            (
                field1 &
                (
                    1UL << index
                )
            ) != 0;


        digitalWrite(
            controlPins[index],
            state
                ? HIGH
                : LOW
        );


        printGPIOStatus(
            controlPins[index],
            state
        );

    }


    /*
       ======================================================
       FIELD 2
       ======================================================

       bit 0 -> GPIO 18
       bit 1 -> GPIO 19
       bit 2 -> GPIO 21
       bit 3 -> GPIO 22
       bit 4 -> GPIO 23
       bit 5 -> GPIO 25
       bit 6 -> GPIO 26
       bit 7 -> GPIO 27
    */

    for (
        uint8_t index = 0;
        index < 8;
        index++
    ) {

        uint8_t bit =
            index;


        bool state =
            (
                field2 &
                (
                    1UL << bit
                )
            ) != 0;


        digitalWrite(
            controlPins[index + 8],
            state
                ? HIGH
                : LOW
        );


        printGPIOStatus(
            controlPins[index + 8],
            state
        );

    }


    /*
       ======================================================
       FIELD 3
       ======================================================

       bit 0 -> GPIO 32
       bit 1 -> GPIO 33
    */

    for (
        uint8_t index = 0;
        index < 2;
        index++
    ) {

        uint8_t bit =
            index;


        bool state =
            (
                field3 &
                (
                    1UL << bit
                )
            ) != 0;


        digitalWrite(
            controlPins[index + 16],
            state
                ? HIGH
                : LOW
        );


        printGPIOStatus(
            controlPins[index + 16],
            state
        );

    }


    Serial.println();

    Serial.println(
        "GPIO update complete."
    );

}


/* =========================================================
   PRINT GPIO
   ========================================================= */

void printGPIOStatus(
    uint8_t gpio,
    bool state
)
{

    Serial.print(
        "GPIO "
    );


    Serial.print(
        gpio
    );


    Serial.print(
        " = "
    );


    Serial.println(
        state
            ? "HIGH"
            : "LOW"
    );

}