#include <WiFi.h>
#include <HTTPClient.h>
#include <Wire.h>
#include "Adafruit_SHT4x.h"

Adafruit_SHT4x sht4 = Adafruit_SHT4x();

const char* ssid     = "Wokwi-GUEST";
const char* password = "";
String writeAPIKey   = "UY7S0A8PA5WAPQPJ";

void conectarWiFi() {
  if (WiFi.status() == WL_CONNECTED) return;

  WiFi.disconnect(true);
  delay(200);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password, 6);

  Serial.print("Conectando a Wokwi-GUEST");
  int intentos = 0;
  while (WiFi.status() != WL_CONNECTED && intentos < 60) {
    delay(250);
    Serial.print(".");
    intentos++;
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWi-Fi Conectado! IP: " + WiFi.localIP().toString());
  } else {
    Serial.println("\nFallo Wi-Fi. Reintentando en el proximo ciclo...");
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  Wire.begin(21, 22);

  if (!sht4.begin()) {
    Serial.println("Error: Sensor SHT40/SHT41 no encontrado en bus I2C (0x44).");
    while (1) delay(10);
  }

  sht4.setPrecision(SHT4X_HIGH_PRECISION);
  sht4.setHeater(SHT4X_NO_HEATER);
  Serial.println("Sensor SHT40/SHT41 inicializado correctamente.");

  conectarWiFi();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    conectarWiFi();
  }

  sensors_event_t humidity, temp;
  if (!sht4.getEvent(&humidity, &temp)) {
    Serial.println("Error al leer el sensor SHT40/SHT41.");
    delay(3000);
    return;
  }

  float temperatura = temp.temperature;
  float humedad = humidity.relative_humidity;

  int estadoFruto = 1;
  String diag = "ESTADO: Condiciones ideales de conservacion";

  if (temperatura > 22.0 || humedad > 95.0) {
    estadoFruto = 3;
    diag = "ALERTA: Rapida maduracion / Riesgo de moho (Botrytis)";
  } else if (humedad < 75.0) {
    estadoFruto = 2;
    diag = "ALERTA: Ambiente seco, riesgo de deshidratacion";
  }

  Serial.println("\n--- Diagnostico en el Borde (Edge) [SHT4x] ---");
  Serial.print("Temperatura: "); Serial.print(temperatura, 2); Serial.println(" C");
  Serial.print("Humedad: ");     Serial.print(humedad, 2);     Serial.println(" %");
  Serial.println(diag);

  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    String url = "http://api.thingspeak.com/update?api_key=" + writeAPIKey +
                 "&field1=" + String(temperatura, 2) +
                 "&field2=" + String(humedad, 2) +
                 "&field3=" + String(estadoFruto);

    http.begin(url);
    int httpCode = http.GET();
    if (httpCode > 0) {
      Serial.print("Codigo HTTP: "); Serial.println(httpCode);
      Serial.print("Entrada ThingSpeak #: "); Serial.println(http.getString());
    } else {
      Serial.print("Error HTTP: "); Serial.println(httpCode);
    }
    http.end();
  }

  delay(20000);
}