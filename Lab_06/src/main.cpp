#define ENABLE_DATABASE

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>


//---------------- WiFi ----------------

#define WIFI_SSID "Daz out"
#define WIFI_PASSWORD "020425@Dazun"

//---------------- Firebase ----------------

#define DATABASE_URL "https://project01-78e78-default-rtdb.firebaseio.com"

void asyncCB(AsyncResult &aResult);

NoAuth no_auth;

FirebaseApp app;
WiFiClientSecure ssl_client;

using AsyncClient = AsyncClientClass;
AsyncClient aClient(ssl_client);

RealtimeDatabase Database;

//---------------- Pins ----------------

#define LDR_PIN 34
#define POT_PIN 35
#define LED_PIN 2

unsigned long lastSendMillis = 0;
const unsigned long sendInterval = 5000;

void setup()
{
    Serial.begin(115200);

    pinMode(LED_PIN, OUTPUT);

    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    Serial.print("Connecting");

    while (WiFi.status() != WL_CONNECTED)
    {
        Serial.print(".");
        delay(500);
    }

    Serial.println();
    Serial.println("WiFi Connected");

    Serial.println(WiFi.localIP());

    ssl_client.setInsecure();

    initializeApp(aClient, app, getAuth(no_auth), asyncCB, "authTask");

    app.getApp<RealtimeDatabase>(Database);

    Database.url(DATABASE_URL);
}

void loop()
{
    app.loop();
    Database.loop();

    if (app.ready() && millis() - lastSendMillis > sendInterval)
    {
        lastSendMillis = millis();

        int ldrValue = analogRead(LDR_PIN);
        int potValue = analogRead(POT_PIN);

        Serial.print("LDR : ");
        Serial.println(ldrValue);

        Serial.print("POT : ");
        Serial.println(potValue);

        Database.set<int>(aClient,
                          "/sensor/ldr/value",
                          ldrValue,
                          asyncCB,
                          "LDR");

        Database.set<int>(aClient,
                          "/sensor/potentiometer/value",
                          potValue,
                          asyncCB,
                          "POT");

        // Read LED state

        String ledState;

        if (Database.get<String>(aClient,
                                 "/sensor/led/state",
                                 ledState))
        {
            if (ledState == "ON")
            {
                digitalWrite(LED_PIN, HIGH);
            }
            else
            {
                digitalWrite(LED_PIN, LOW);
            }
        }
    }
}

void asyncCB(AsyncResult &aResult)
{
    if (aResult.isError())
    {
        Serial.println(aResult.error().message());
    }

    if (aResult.available())
    {
        Serial.println(aResult.c_str());
    }
}