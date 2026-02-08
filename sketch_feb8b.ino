#include <WiFi.h>
#include "DHT.h"

/* ------------------ WiFi Details ------------------ */
const char* ssid = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD";

/* ------------------ ThingSpeak -------------------- */
const char* server = "api.thingspeak.com";
String apiKey = "YOUR_THINGSPEAK_API_KEY";
WiFiClient client;

/* ------------------ Pin Definitions ---------------- */
#define DHTPIN 4
#define DHTTYPE DHT11
#define GAS_PIN 34
#define HELMET_PIN 15
#define BUZZER 23

/* ------------------ Objects ------------------------ */
DHT dht(DHTPIN, DHTTYPE);

/* ------------------ Thresholds -------------------- */
int gasLimit = 300;        // Adjust experimentally
float tempLimit = 45.0;    // °C

void setup() {
  Serial.begin(9600);

  pinMode(GAS_PIN, INPUT);
  pinMode(HELMET_PIN, INPUT);
  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);

  dht.begin();

  // WiFi Connection
  Serial.print("Connecting to WiFi");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected!");
}

void loop() {
  /* ------------------ Read Sensors ------------------ */
  int gasValue = analogRead(GAS_PIN);
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();
  int helmetStatus = digitalRead(HELMET_PIN);

  /* ------------------ Display ----------------------- */
  Serial.println("------ SMART HELMET DATA ------");
  Serial.print("Helmet Status: ");
  Serial.println(helmetStatus ? "WORN" : "NOT WORN");

  Serial.print("Gas Level: ");
  Serial.println(gasValue);

  Serial.print("Temperature: ");
  Serial.print(temperature);
  Serial.println(" °C");

  Serial.print("Humidity: ");
  Serial.print(humidity);
  Serial.println(" %");

  /* ------------------ Alert Logic ------------------- */
  bool danger = false;

  if (!helmetStatus) {
    Serial.println("⚠️ Helmet Not Worn!");
    danger = true;
  }

  if (gasValue > gasLimit) {
    Serial.println("⚠️ Dangerous Gas Detected!");
    danger = true;
  }

  if (temperature > tempLimit) {
    Serial.println("⚠️ High Temperature!");
    danger = true;
  }

  digitalWrite(BUZZER, danger ? HIGH : LOW);

  /* ------------------ ThingSpeak Upload ------------- */
  if (client.connect(server, 80)) {
    String url = "/update?api_key=" + apiKey +
                 "&field1=" + String(helmetStatus) +
                 "&field2=" + String(gasValue) +
                 "&field3=" + String(temperature) +
                 "&field4=" + String(humidity);

    client.print(String("GET ") + url + " HTTP/1.1\r\n" +
                 "Host: " + server + "\r\n" +
                 "Connection: close\r\n\r\n");

    Serial.println("Data Sent to ThingSpeak");
  }

  client.stop();
  delay(15000);   // ThingSpeak delay
}
