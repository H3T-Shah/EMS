#include "DHT.h"

#define SOIL_PIN     A5
#define DHT_PIN      2
#define DHT_PWR_PIN  4

#define RELAY_PIN    8

DHT dht22(DHT_PIN, DHT22);
DHT dht11(DHT_PIN, DHT11);
DHT* sensor = nullptr;   // whichever one answers

const int dryThreshold = 450;   // above -> pump ON
const int wetThreshold = 300;   // below -> pump OFF
const unsigned long MAX_RUN_MS  = 10000;  // max 10 s per run
const unsigned long COOLDOWN_MS = 60000;  // 1 min between runs

bool pumpOn = false;
unsigned long pumpStart = 0;
unsigned long lastStop = 0;

void pump(bool on) {
  digitalWrite(RELAY_PIN, on ? LOW : HIGH);   // active-low relay
  pumpOn = on;
  if (on) pumpStart = millis();
  else    lastStop  = millis();
  Serial.println(on ? "Action: PUMP ON" : "Action: PUMP OFF");
}

void detectDHT() {
  dht22.begin();
  delay(2500);
  if (!isnan(dht22.readTemperature())) { sensor = &dht22; Serial.println("Found DHT22"); return; }

  dht11.begin();
  delay(2500);
  if (!isnan(dht11.readTemperature())) { sensor = &dht11; Serial.println("Found DHT11"); return; }

  Serial.println("NO DHT RESPONSE: check + -> D4, out -> D2, - -> GND");
}

void setup() {
  digitalWrite(RELAY_PIN, HIGH);   // relay OFF before output
  pinMode(RELAY_PIN, OUTPUT);

  pinMode(DHT_PWR_PIN, OUTPUT);
  digitalWrite(DHT_PWR_PIN, HIGH); // 5V for DHT
  delay(2000);

  Serial.begin(9600);
  detectDHT();
}

void loop() {
  float temp = NAN, hum = NAN;
  if (sensor) {
    temp = sensor->readTemperature();
    hum  = sensor->readHumidity();
  }
  int soilRaw = analogRead(SOIL_PIN);

  Serial.print("Temp: "); Serial.print(temp);
  Serial.print("C | Hum: "); Serial.print(hum);
  Serial.print("% | Soil Raw: "); Serial.println(soilRaw);

  bool hot = !isnan(temp) && temp > 30.0;

  if (!pumpOn && millis() - lastStop > COOLDOWN_MS &&
      (soilRaw > dryThreshold || (soilRaw > dryThreshold - 100 && hot))) {
    pump(true);
  }
  if (pumpOn && (soilRaw < wetThreshold || millis() - pumpStart > MAX_RUN_MS)) {
    pump(false);
  }

  delay(2000);
}