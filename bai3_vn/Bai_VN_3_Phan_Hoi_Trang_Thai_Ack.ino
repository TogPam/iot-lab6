#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// ================= CẤU HÌNH THÔNG SỐ WI-FI & MQTT =================
const char* ssid        = "YOUR_WIFI_SSID";
const char* password    = "YOUR_WIFI_PASSWORD";
const char* mqtt_server = "broker.hivemq.com";
const int   mqtt_port   = 1883;

// Topic nhận lệnh và Topic gửi xác nhận phản hồi (ACK)
const char* cmd_topic    = "home/device/cmd";
const char* status_topic = "home/device/status";

// Chân điều khiển thiết bị (Light / Relay)
const int LIGHT_PIN = 2;

WiFiClient espClient;
PubSubClient client(espClient);

// Hàm gửi xác nhận trạng thái (Acknowledgment / Status feedback)
void sendFeedback(const char* deviceName, const char* currentStatus, const char* msg) {
  StaticJsonDocument<256> ackDoc;
  ackDoc["device"]    = deviceName;
  ackDoc["status"]    = currentStatus;
  ackDoc["timestamp"] = millis() / 1000;
  ackDoc["message"]   = msg;

  char ackBuffer[256];
  serializeJson(ackDoc, ackBuffer);

  Serial.println("\n[FEEDBACK LOOP] Đóng gói bản tin phản hồi trạng thái:");
  Serial.print("-> Publish to Topic: ");
  Serial.println(status_topic);
  Serial.print("-> JSON Payload    : ");
  Serial.println(ackBuffer);

  // Publish lên Topic trạng thái
  bool sent = client.publish(status_topic, ackBuffer);
  if (sent) {
    Serial.println("==> GỬI ACK THÀNH CÔNG VỀ HỆ THỐNG GIÁM SÁT!");
  } else {
    Serial.println("==> GỬI ACK THẤT BẠI!");
  }
}

// Hàm Callback nhận lệnh điều khiển
void callback(char* topic, byte* payload, unsigned int length) {
  Serial.println("\n===========================================");
  Serial.print("[NHẬN LỆNH ĐIỀU KHIỂN] Topic: ");
  Serial.println(topic);

  StaticJsonDocument<256> doc;
  DeserializationError err = deserializeJson(doc, payload, length);

  if (err) {
    Serial.print("-> Lỗi định dạng JSON: ");
    Serial.println(err.c_str());
    sendFeedback("unknown", "ERROR", "Invalid JSON format");
    return;
  }

  const char* device = doc["device"];
  const char* command = doc["command"]; // Nhận lệnh ON hoặc OFF

  // Nếu trong JSON dùng key "action" hoặc "state" thay vì "command", ta bắt thêm fallback
  if (command == nullptr && doc.containsKey("state")) {
    command = doc["state"];
  }

  if (device != nullptr && command != nullptr) {
    if (strcmp(device, "light") == 0) {
      if (strcmp(command, "ON") == 0) {
        digitalWrite(LIGHT_PIN, HIGH);
        Serial.println("-> Phần cứng: Đèn đã được BẬT.");
        // Gửi ngay bản tin phản hồi (ACK)
        sendFeedback("light", "ON", "Execution successful");
      } 
      else if (strcmp(command, "OFF") == 0) {
        digitalWrite(LIGHT_PIN, LOW);
        Serial.println("-> Phần cứng: Đèn đã được TẮT.");
        // Gửi ngay bản tin phản hồi (ACK)
        sendFeedback("light", "OFF", "Execution successful");
      } 
      else {
        Serial.println("-> Cảnh báo: Lệnh không hợp lệ!");
        sendFeedback("light", "UNKNOWN", "Invalid command value");
      }
    } else {
      Serial.println("-> Không tìm thấy thiết bị yêu cầu!");
      sendFeedback(device, "NOT_FOUND", "Device not found");
    }
  } else {
    Serial.println("-> Lệnh thiếu trường 'device' hoặc 'command'!");
    sendFeedback("unknown", "BAD_REQUEST", "Missing fields");
  }
  Serial.println("===========================================");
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
  Serial.println("\n-> Wi-Fi đã kết nối thành công!");
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Đang kết nối MQTT Broker... ");
    String clientId = "ESP32_AckNode_" + String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.println("ĐÃ KẾT NỐI!");
      client.subscribe(cmd_topic);
      Serial.print("-> Đã subscribe topic nhận lệnh: ");
      Serial.println(cmd_topic);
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
  Serial.println("\n--- BÀI VN 3: CƠ CHẾ PHẢN HỒI TRẠNG THÁI (FEEDBACK LOOP / ACK) ---");

  pinMode(LIGHT_PIN, OUTPUT);
  digitalWrite(LIGHT_PIN, LOW);

  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();
}

