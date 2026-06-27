#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

const char *WIFI_SSID = "YOUR_WIFI_SSID";
const char *WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";

const char *MQTT_HOST = "k0761227.ala.asia-southeast1.emqxsl.com";
const int MQTT_PORT = 8883;
const char *MQTT_USERNAME = "YOUR_MQTT_USERNAME";
const char *MQTT_PASSWORD = "YOUR_MQTT_PASSWORD";

const char *COMMAND_TOPIC = "polytunnel/001/command";
const char *STATUS_TOPIC = "polytunnel/001/status";
const char *ACK_TOPIC = "polytunnel/001/ack";

const int VALVE_RELAY_PIN = 26;
const int MOTOR_RELAY_PIN = 27;

// Most relay modules used with ESP32 boards are active-low.
const int RELAY_ON = LOW;
const int RELAY_OFF = HIGH;

WiFiClientSecure secureClient;
PubSubClient mqttClient(secureClient);

bool valveOn = false;
bool motorOn = false;

void publishJson(const char *topic, const JsonDocument &doc) {
  char payload[256];
  size_t length = serializeJson(doc, payload, sizeof(payload));
  mqttClient.publish(topic, reinterpret_cast<const uint8_t *>(payload), static_cast<unsigned int>(length));
}

void publishStatus() {
  StaticJsonDocument<192> doc;
  doc["valve"] = valveOn ? "on" : "off";
  doc["motor"] = motorOn ? "on" : "off";
  doc["wifi_rssi"] = WiFi.RSSI();
  doc["uptime_ms"] = millis();
  publishJson(STATUS_TOPIC, doc);
}

void publishAck(const char *device, const char *action, bool accepted, const char *message) {
  StaticJsonDocument<192> doc;
  doc["device"] = device;
  doc["action"] = action;
  doc["accepted"] = accepted;
  doc["message"] = message;
  doc["timestamp"] = millis();
  publishJson(ACK_TOPIC, doc);
}

void setRelay(const char *device, const char *action) {
  bool turnOn = strcmp(action, "on") == 0;

  if (strcmp(device, "valve") == 0) {
    valveOn = turnOn;
    digitalWrite(VALVE_RELAY_PIN, turnOn ? RELAY_ON : RELAY_OFF);
  } else if (strcmp(device, "motor") == 0) {
    motorOn = turnOn;
    digitalWrite(MOTOR_RELAY_PIN, turnOn ? RELAY_ON : RELAY_OFF);
  }
}

void onMqttMessage(char *topic, byte *payload, unsigned int length) {
  if (strcmp(topic, COMMAND_TOPIC) != 0) {
    return;
  }

  StaticJsonDocument<256> doc;
  DeserializationError error = deserializeJson(doc, payload, length);

  if (error) {
    publishAck("unknown", "unknown", false, "Invalid JSON");
    return;
  }

  const char *device = doc["device"] | "";
  const char *action = doc["action"] | "";
  bool validDevice = strcmp(device, "valve") == 0 || strcmp(device, "motor") == 0;
  bool validAction = strcmp(action, "on") == 0 || strcmp(action, "off") == 0;

  if (!validDevice || !validAction) {
    publishAck(device, action, false, "Unsupported device or action");
    return;
  }

  setRelay(device, action);
  publishAck(device, action, true, "Command applied");
  publishStatus();
}

void connectWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
}

void connectMqtt() {
  while (!mqttClient.connected()) {
    String clientId = "esp32-polytunnel-" + String((uint32_t)ESP.getEfuseMac(), HEX);

    if (mqttClient.connect(clientId.c_str(), MQTT_USERNAME, MQTT_PASSWORD)) {
      mqttClient.subscribe(COMMAND_TOPIC, 1);
      publishStatus();
    } else {
      delay(3000);
    }
  }
}

void setup() {
  pinMode(VALVE_RELAY_PIN, OUTPUT);
  pinMode(MOTOR_RELAY_PIN, OUTPUT);
  digitalWrite(VALVE_RELAY_PIN, RELAY_OFF);
  digitalWrite(MOTOR_RELAY_PIN, RELAY_OFF);

  connectWifi();

  secureClient.setInsecure();
  mqttClient.setServer(MQTT_HOST, MQTT_PORT);
  mqttClient.setCallback(onMqttMessage);
  mqttClient.setBufferSize(512);
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    connectWifi();
  }

  if (!mqttClient.connected()) {
    connectMqtt();
  }

  mqttClient.loop();
}
