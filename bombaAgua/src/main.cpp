#include <Arduino.h>
#include <WiFi.h>
#include "internet.h"
#include "senha.h"
#include <PubSubClient.h>

// ========================= L298N =========================
const int IN1_PIN = 18;
const int IN2_PIN = 19;
const int ENA_PIN = 23;

const int canalPWM = 0;
const int freqPWM = 5000;
const int resolucaoPWM = 8;

// ========================= MQTT =========================
const char* mqtt_server = "broker.hivemq.com";
const int mqtt_port = 1883;

const char* mqtt_topic_cmd = "niwa/BombaAgua";

WiFiClient espClient;
PubSubClient mqttClient(espClient);

void ligarBomba() {
  Serial.println("LIGANDO BOMBA (L298N)");

  digitalWrite(IN1_PIN, HIGH);
  digitalWrite(IN2_PIN, LOW);
  ledcWrite(canalPWM, 255);  
}

void desligarBomba() {
  Serial.println("DESLIGANDO BOMBA");
  
  ledcWrite(canalPWM, 0);
  digitalWrite(IN1_PIN, LOW);
  digitalWrite(IN2_PIN, LOW);
}


void mqttCallback(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (unsigned int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }

  Serial.println("===== CALLBACK MQTT =====");
  Serial.print("Comando recebido: ");
  Serial.println(msg);

  if (msg == "ATIVADO") {
    ligarBomba();
  }
  else if (msg == "DESATIVADO") {
    desligarBomba();
  }
}

void reconnectMQTT() {
  while (!mqttClient.connected()) {
    Serial.print("Reconectando ao MQTT...");
    if (mqttClient.connect("ESP32Bomba")) {
      Serial.println("Conectado!");
      mqttClient.subscribe(mqtt_topic_cmd);
    } else {
      Serial.print("Falha rc=");
      Serial.println(mqttClient.state());
      delay(2000);
    }
  }
}


void setup() {
  Serial.begin(115200);

  // L298N
  pinMode(IN1_PIN, OUTPUT);
  pinMode(IN2_PIN, OUTPUT);

  ledcSetup(canalPWM, freqPWM, resolucaoPWM);
  ledcAttachPin(ENA_PIN, canalPWM);

  desligarBomba();

  // WiFi + MQTT
  conectaWiFi();
  mqttClient.setServer(mqtt_server, mqtt_port);
  mqttClient.setCallback(mqttCallback);

  Serial.println("Sistema iniciado!");
}


void loop() {
  checkWiFi();

  if (!mqttClient.connected()) {
    reconnectMQTT();
  }

  mqttClient.loop();
}
