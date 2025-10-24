#include <SPI.h>
#include <MFRC522.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <HTTPClient.h>  // เพิ่ม library สำหรับ HTTP POST

// ------------------- RFID -------------------
#define RST_PIN 22
#define SS_PIN  21
MFRC522 mfrc522(SS_PIN, RST_PIN);

// ------------------- WiFi -------------------
const char* ssid = "PRAMUAN327_2.4G";
const char* password = "pramuan327";
const char* serverUrl = "http://192.168.1.148/api/save_rfid.php"; // URL API

// ------------------- MQTT -------------------
const char* mqtt_server = "broker.hivemq.com";
WiFiClient espClient;
PubSubClient client(espClient);

// ------------------- ฟังก์ชันเชื่อม WiFi -------------------
void setup_wifi() {
  Serial.println();
  Serial.print("Connecting to WiFi: ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("WiFi connected ✅");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
}

// ------------------- ฟังก์ชันเชื่อม MQTT -------------------
void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    String clientId = "ESP32Client-" + String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.println("connected ✅");
      client.subscribe("test_rfid");
      client.publish("esp32/status", "ESP32 connected");
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" try again in 5 seconds");
      delay(5000);
    }
  }
}

// ------------------- Setup -------------------
void setup() {
  Serial.begin(115200);
  SPI.begin();
  mfrc522.PCD_Init();
  Serial.println("Ready to scan card...");

  setup_wifi();
  client.setServer(mqtt_server, 1883);
}

// ------------------- Loop -------------------
void loop() {
  if (!client.connected()) reconnect();
  client.loop();

  // อ่าน RFID ถ้ามีการ์ดใหม่
  if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
    String uidStr = "";
    for (byte i = 0; i < mfrc522.uid.size; i++) {
      if (mfrc522.uid.uidByte[i] < 0x10) uidStr += "0";
      uidStr += String(mfrc522.uid.uidByte[i], HEX);
    }
    uidStr.toUpperCase();

    Serial.print("Card UID: ");
    Serial.println(uidStr);

    // ส่ง MQTT
    client.publish("esp32/rfid", uidStr.c_str());
    client.publish("test_rfid", uidStr.c_str());

    // ส่ง HTTP POST ไป API
    if (WiFi.status() == WL_CONNECTED) {
      Serial.println("Sending POST to API...");
      HTTPClient http;
      http.begin(serverUrl);
      http.addHeader("Content-Type", "application/x-www-form-urlencoded");

      String postData = "uid=" + uidStr + "&name=Unknown&role=student&action=entry";
      int httpCode = http.POST(postData);

      if (httpCode > 0) {
        Serial.print("HTTP Response code: ");
        Serial.println(httpCode);
        Serial.println(http.getString());  // แสดง response จาก PHP
      } else {
        Serial.println("HTTP POST failed");
      }
      http.end();
    }

    mfrc522.PICC_HaltA();
    delay(1500); // เว้นเวลาเล็กน้อยก่อนอ่านใหม่
  }
}
