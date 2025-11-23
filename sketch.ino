#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <Adafruit_BME280.h>
#include <Adafruit_Sensor.h>

// =======================
// CONFIGURAÇÕES DE REDE (Wokwi)
// =======================
const char* WIFI_SSID     = "Wokwi-GUEST"; //todo: professor,colocar o SSID da sua rede Wi-Fi caso não esteja usando o Wokwi
const char* WIFI_PASSWORD = "";

// Broker MQTT público de teste
const char* MQTT_SERVER   = "broker.hivemq.com";
const uint16_t MQTT_PORT  = 1883;
const char* MQTT_CLIENT_ID = "HealthIoT-ESP32-Bruno";

// Tópicos MQTT
const char* TOPIC_TEMP        = "iot/health/temp";
const char* TOPIC_BPM         = "iot/health/bpm";
const char* TOPIC_ALERT       = "iot/health/alert";
const char* TOPIC_BUZZER_CMD  = "iot/health/buzzer/cmd";
const char* TOPIC_BUZZER_STATE= "iot/health/buzzer/state";

// =======================
// PINAGEM (baseado no seu diagram.json)
// =======================
const int PULSE_PIN  = 34;  // potenciômetro simulando sensor de pulso
const int BUZZER_PIN = 26;  // buzzer

Adafruit_BME280 bme;
bool bmeOk = false;

// =======================
// PARÂMETROS DO PROJETO
// =======================
const unsigned long PUBLISH_INTERVAL_MS = 5000;
const float TEMP_THRESHOLD = 37.8;   // °C
const int   BPM_THRESHOLD  = 110;    // bpm

WiFiClient espClient;
PubSubClient mqttClient(espClient);
unsigned long lastPublishMillis = 0;

// =======================
// WI-FI / MQTT
// =======================

void connectWiFi() {
  Serial.print("Conectando ao WiFi: ");
  Serial.println(WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi conectado!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
}

void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String message;
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }

  Serial.print("Mensagem recebida [");
  Serial.print(topic);
  Serial.print("]: ");
  Serial.println(message);

  if (String(topic) == TOPIC_BUZZER_CMD) {
    message.trim();
    message.toUpperCase();

    if (message == "ON" || message == "1") {
      digitalWrite(BUZZER_PIN, HIGH);
      mqttClient.publish(TOPIC_BUZZER_STATE, "ON");
    } else if (message == "OFF" || message == "0") {
      digitalWrite(BUZZER_PIN, LOW);
      mqttClient.publish(TOPIC_BUZZER_STATE, "OFF");
    }
  }
}

void connectMQTT() {
  while (!mqttClient.connected()) {
    Serial.print("Conectando ao broker MQTT...");
    if (mqttClient.connect(MQTT_CLIENT_ID)) {
      Serial.println("conectado!");
      mqttClient.subscribe(TOPIC_BUZZER_CMD);
      Serial.print("Assinado: ");
      Serial.println(TOPIC_BUZZER_CMD);
    } else {
      Serial.print("falha, rc=");
      Serial.print(mqttClient.state());
      Serial.println(" tentando novamente em 5s...");
      delay(5000);
    }
  }
}

// =======================
// LEITURA DOS SENSORES
// =======================

float readTemperatureC() {
  if (!bmeOk) return NAN;
  return bme.readTemperature();
}

int readPulseAsBPM() {
  int raw = analogRead(PULSE_PIN);      // 0..4095
  int bpm = map(raw, 0, 4095, 50, 140); // faixa simulada de 50 a 140 bpm
  return bpm;
}

void beepAlert(unsigned int durationMs) {
  for (int i = 0; i < 3; i++) {        // 3 bips
    digitalWrite(BUZZER_PIN, HIGH);
    delay(durationMs);                 // tempo ligado
    digitalWrite(BUZZER_PIN, LOW);
    delay(150);                        // pausa entre os bips
  }
}

void publishSensorData() {
  float tempC = readTemperatureC();
  int bpm     = readPulseAsBPM();

  char tempPayload[64];
  char bpmPayload[64];

  snprintf(tempPayload, sizeof(tempPayload),
           "{\"value\": %.2f}", tempC);
  snprintf(bpmPayload, sizeof(bpmPayload),
           "{\"value\": %d}", bpm);

  Serial.print("Publicando temperatura: ");
  Serial.println(tempPayload);
  mqttClient.publish(TOPIC_TEMP, tempPayload);

  Serial.print("Publicando BPM: ");
  Serial.println(bpmPayload);
  mqttClient.publish(TOPIC_BPM, bpmPayload);

  bool tempHigh = (!isnan(tempC) && tempC > TEMP_THRESHOLD);
  bool bpmHigh  = (bpm > BPM_THRESHOLD);

  if (tempHigh || bpmHigh) {
    beepAlert(1000);

    String alertMsg = "{";
    if (tempHigh) alertMsg += "\"tempHigh\": true";
    if (tempHigh && bpmHigh) alertMsg += ", ";
    if (bpmHigh)  alertMsg += "\"bpmHigh\": true";
    alertMsg += "}";

    Serial.print("Publicando ALERTA: ");
    Serial.println(alertMsg);
    mqttClient.publish(TOPIC_ALERT, alertMsg.c_str());
  }
}

// =======================
// SETUP E LOOP
// =======================

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("Iniciando HealthIoT...");

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  Wire.begin();

  if (!bme.begin(0x76)) {
    Serial.println("BME280 não encontrado!");
  } else {
    Serial.println("BME280 inicializado.");
    bmeOk = true;
  }

  connectWiFi();

  mqttClient.setServer(MQTT_SERVER, MQTT_PORT);
  mqttClient.setCallback(mqttCallback);
}


void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }

  if (!mqttClient.connected()) {
    connectMQTT();
  }

  mqttClient.loop();

  unsigned long now = millis();
  if (now - lastPublishMillis >= PUBLISH_INTERVAL_MS) {
    lastPublishMillis = now;
    publishSensorData();
  }
}
