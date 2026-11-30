#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// ================= CẤU HÌNH THÔNG SỐ =================
const char* ssid        = "YOUR_WIFI_SSID";         // Thay bằng tên Wi-Fi của bạn
const char* password    = "YOUR_WIFI_PASSWORD";     // Thay bằng mật khẩu Wi-Fi
const char* mqtt_server = "broker.hivemq.com";
const int   mqtt_port   = 1883;

const char* pub_topic   = "home/living_room/sensor";
const char* sub_topic   = "home/living_room/control";

const int RELAY_PIN = 2; // Chân LED/Relay điều khiển

WiFiClient espClient;
PubSubClient client(espClient);

unsigned long previousMillis = 0;
const long publishInterval = 5000; // Chu kỳ publish 5 giây

// -------------------------------------------------------------
// Hàm Callback: Xử lý tức thì khi có lệnh gửi xuống
// -------------------------------------------------------------
void callback(char* topic, byte* payload, unsigned int length) {
  Serial.println("\n[SỰ KIỆN] Nhận lệnh điều khiển từ Broker!");

  StaticJsonDocument<256> doc;
  DeserializationError error = deserializeJson(doc, payload, length);

  if (error) {
    Serial.print("-> Lỗi parse JSON: ");
    Serial.println(error.c_str());
    return;
  }

  const char* device = doc["device"];
  const char* state  = doc["state"];

  if (device != nullptr && state != nullptr) {
    if (strcmp(device, "relay_1") == 0) {
      if (strcmp(state, "ON") == 0) {
        digitalWrite(RELAY_PIN, HIGH);
        Serial.println("==> LỆNH THỰC THI NGAY LẬP TỨC: BẬT RELAY 1");
      } else if (strcmp(state, "OFF") == 0) {
        digitalWrite(RELAY_PIN, LOW);
        Serial.println("==> LỆNH THỰC THI NGAY LẬP TỨC: TẮT RELAY 1");
      }
    }
  }
}

// -------------------------------------------------------------
// Hàm Publish định kỳ: Đọc cảm biến và gửi JSON
// -------------------------------------------------------------
void publishSensorData() {
  float temp = random(250, 320) / 10.0;
  float hum  = random(600, 800) / 10.0;

  StaticJsonDocument<256> doc;
  doc["device_id"]   = "ESP32_SYSTEM_SYNC";
  doc["temperature"] = temp;
  doc["humidity"]    = hum;
  doc["timestamp"]   = millis() / 1000;

  char jsonBuffer[256];
  serializeJson(doc, jsonBuffer);

  Serial.print("[Định kỳ 5s] Publish Sensor -> ");
  Serial.println(jsonBuffer);

  client.publish(pub_topic, jsonBuffer);
}

void setup_wifi() {
  delay(10);
  Serial.print("\nĐang kết nối Wi-Fi: ");
  Serial.println(ssid);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n-> Wi-Fi đã kết nối!");
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Đang kết nối lại MQTT... ");
    String clientId = "ESP32_Sync_" + String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.println("ĐÃ KẾT NỐI!");
      client.subscribe(sub_topic);
      Serial.print("-> Đã subscribe: ");
      Serial.println(sub_topic);
    } else {
      Serial.print("Thất bại rc=");
      Serial.print(client.state());
      Serial.println(". Thử lại sau 3s...");
      delay(3000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n--- BÀI 5: HỆ THỐNG PUB/SUB ĐỒNG BỘ KHÔNG BỊ NGHẼN ---");

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);

  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
}

void loop() {
  // 1. Kiểm tra kết nối MQTT
  if (!client.connected()) {
    reconnect();
  }

  // 2. DUY TRÌ LẮNG NGHE LỆNH LIÊN TỤC (KHÔNG BỊ BLOCK BỞI DELAY)
  client.loop();

  // 3. ĐIỀU PHỐI TÁC VỤ GỬI DỮ LIỆU ĐỊNH KỲ BẰNG MILLIS()
  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= publishInterval) {
    previousMillis = currentMillis;
    publishSensorData();
  }
}

