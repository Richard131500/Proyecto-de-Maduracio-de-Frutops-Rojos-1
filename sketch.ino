#include <WiFi.h>
#include <HTTPClient.h>
#include "DHT.h"

#define DHTPIN 4
#define DHTTYPE DHT22

DHT dht(DHTPIN, DHTTYPE);

// Red virtual de Wokwi
const char* ssid     = "Wokwi-GUEST";
const char* password = "";

// Clave de escritura de tu canal en ThingSpeak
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
    Serial.print("\nFallo Wi-Fi (estado: ");
    Serial.print(WiFi.status());
    Serial.println("). Reintentando en el proximo ciclo...");
  }
}

void setup() {
  Serial.begin(115200);
  dht.begin();
  delay(2000);
  conectarWiFi();
}

void loop() {
  // 1. Verificar conexión Wi-Fi
  if (WiFi.status() != WL_CONNECTED) {
    conectarWiFi();
  }

  // 2. Lectura del sensor DHT22
  float humedad = dht.readHumidity();
  float temperatura = dht.readTemperature();

  if (isnan(humedad) || isnan(temperatura)) {
    Serial.println("Error al leer el sensor DHT22.");
    delay(3000);
    return;
  }

  // 3. Edge Computing: diagnóstico local de frutos rojos
  int estadoFruto = 1;
  String diag = "ESTADO: Condiciones ideales de conservacion";

  if (temperatura > 22.0 || humedad > 95.0) {
    estadoFruto = 3;
    diag = "ALERTA: Rapida maduracion / Riesgo de moho (Botrytis)";
  } else if (humedad < 75.0) {
    estadoFruto = 2;
    diag = "ALERTA: Ambiente seco, riesgo de deshidratacion";
  }

  Serial.println("\n--- Diagnostico en el Borde (Edge) ---");
  Serial.print("Temperatura: "); Serial.print(temperatura, 2); Serial.println(" C");
  Serial.print("Humedad: ");     Serial.print(humedad, 2);     Serial.println(" %");
  Serial.println(diag);

  // 4. Envío de datos a ThingSpeak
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

  // 5. Espera de 20 segundos (respeta el limite de 15 s de ThingSpeak)
  delay(20000);
}