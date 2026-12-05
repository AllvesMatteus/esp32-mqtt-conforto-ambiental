#include <WiFi.h>
#include <PubSubClient.h>
#include <DHTesp.h>
#include <math.h>

const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASS = "";

const char* MQTT_BROKER = "broker.hivemq.com";
const uint16_t MQTT_PORT = 1883;

const char* TOPIC_TELEMETRY = "mackenzie/ods3/10730716/telemetria";
const char* TOPIC_STATUS = "mackenzie/ods3/10730716/status";
const char* TOPIC_COMMAND = "mackenzie/ods3/10730716/comando";

const int DHT_PIN = 15;
const int RELAY_PIN = 4;

const float HUMIDITY_MIN = 40.0f;
const float TEMP_MAX = 28.0f;
const unsigned long READ_INTERVAL_MS = 2000;
const unsigned long PUBLISH_INTERVAL_MS = 5000;

WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);
DHTesp dhtSensor;

bool autoMode = true;
bool relayState = false;
float lastTemperature = -999.0f;
float lastHumidity = -999.0f;
unsigned long lastReadMs = 0;
unsigned long lastPublishMs = 0;
unsigned long lastReconnectMs = 0;

void setRelayState(bool state) {
  relayState = state;
  digitalWrite(RELAY_PIN, state ? HIGH : LOW);
}

void publishStatus(const char* eventName) {
  char payload[180];
  snprintf(
    payload,
    sizeof(payload),
    "{\"evento\":\"%s\",\"modo\":\"%s\",\"atuador\":\"%s\",\"uptime_ms\":%lu}",
    eventName,
    autoMode ? "AUTO" : "MANUAL",
    relayState ? "LIGADO" : "DESLIGADO",
    millis()
  );
  mqttClient.publish(TOPIC_STATUS, payload);
}

void publishTelemetry(float temperature, float humidity, bool alertCondition) {
  char payload[220];
  snprintf(
    payload,
    sizeof(payload),
    "{\"temperatura\":%.1f,\"umidade\":%.1f,\"risco_saude\":\"%s\",\"modo\":\"%s\",\"atuador\":\"%s\",\"uptime_ms\":%lu}",
    temperature,
    humidity,
    alertCondition ? "ALERTA" : "NORMAL",
    autoMode ? "AUTO" : "MANUAL",
    relayState ? "LIGADO" : "DESLIGADO",
    millis()
  );
  mqttClient.publish(TOPIC_TELEMETRY, payload);
  Serial.printf("[%lu ms] [SENSOR -> MQTT] %s\n", millis(), payload);
}

void handleMqttMessage(char* topic, byte* payload, unsigned int length) {
  if (strcmp(topic, TOPIC_COMMAND) != 0 || length == 0 || length >= 32) {
    return;
  }

  char command[32];
  memcpy(command, payload, length);
  command[length] = '\0';

  String cmd = String(command);
  cmd.trim();
  cmd.toUpperCase();

  if (cmd == "LIGAR") {
    autoMode = false;
    setRelayState(true);
    Serial.printf("[%lu ms] [MQTT -> ATUADOR] Comando LIGAR executado (Rele LIGADO)\n", millis());
    publishStatus("COMANDO_LIGAR");
  } else if (cmd == "DESLIGAR") {
    autoMode = false;
    setRelayState(false);
    Serial.printf("[%lu ms] [MQTT -> ATUADOR] Comando DESLIGAR executado (Rele DESLIGADO)\n", millis());
    publishStatus("COMANDO_DESLIGAR");
  } else if (cmd == "AUTO") {
    autoMode = true;
    Serial.printf("[%lu ms] [MQTT -> ATUADOR] Modo AUTO restaurado\n", millis());
    publishStatus("MODO_AUTO");
  }
}

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.print("Conectando ao Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(250);
    Serial.print(".");
  }
  Serial.printf("\nWi-Fi conectado | IP: %s\n", WiFi.localIP().toString().c_str());
}

void ensureMqttConnection() {
  if (mqttClient.connected()) {
    return;
  }
  unsigned long now = millis();
  if (now - lastReconnectMs < 3000) {
    return;
  }
  lastReconnectMs = now;

  String clientId = "MackenzieODS3-10730716-" + String((uint32_t)esp_random(), HEX);
  if (mqttClient.connect(clientId.c_str())) {
    mqttClient.subscribe(TOPIC_COMMAND);
    Serial.printf("[%lu ms] MQTT conectado ao broker %s\n", millis(), MQTT_BROKER);
    publishStatus("ONLINE");
  } else {
    Serial.printf("[%lu ms] Falha MQTT (rc=%d), tentando novamente...\n", millis(), mqttClient.state());
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  setRelayState(false);
  dhtSensor.setup(DHT_PIN, DHTesp::DHT22);

  connectWiFi();
  mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
  mqttClient.setBufferSize(512);
  mqttClient.setCallback(handleMqttMessage);
  ensureMqttConnection();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }
  ensureMqttConnection();
  mqttClient.loop();

  unsigned long now = millis();
  if (now - lastReadMs < READ_INTERVAL_MS) {
    return;
  }
  lastReadMs = now;

  TempAndHumidity data = dhtSensor.getTempAndHumidity();
  if (isnan(data.temperature) || isnan(data.humidity)) {
    return;
  }

  bool alertCondition = (data.humidity < HUMIDITY_MIN) || (data.temperature > TEMP_MAX);
  bool previousRelayState = relayState;

  if (autoMode && relayState != alertCondition) {
    setRelayState(alertCondition);
    Serial.printf(
      "[%lu ms] [AUTO ODS3] Condicao %s -> Rele %s\n",
      millis(),
      alertCondition ? "ALERTA" : "NORMAL",
      relayState ? "LIGADO" : "DESLIGADO"
    );
  }

  bool significantChange =
    (fabs(data.temperature - lastTemperature) >= 0.5f) ||
    (fabs(data.humidity - lastHumidity) >= 1.0f) ||
    (relayState != previousRelayState);

  if (mqttClient.connected() && (significantChange || (now - lastPublishMs >= PUBLISH_INTERVAL_MS))) {
    lastTemperature = data.temperature;
    lastHumidity = data.humidity;
    lastPublishMs = now;
    publishTelemetry(data.temperature, data.humidity, alertCondition);
  }
}