#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// ================= CẤU HÌNH THÔNG SỐ WI-FI & MQTT =================
const char* ssid        = "YOUR_WIFI_SSID";         // Thay bằng tên Wi-Fi của bạn
const char* password    = "YOUR_WIFI_PASSWORD";     // Thay bằng mật khẩu Wi-Fi
const char* mqtt_server = "broker.hivemq.com";          // MQTT Broker công cộng miễn phí
const int   mqtt_port   = 1883;
const char* pub_topic   = "home/living_room/sensor";

WiFiClient espClient;
PubSubClient client(espClient);

unsigned long lastMsg = 0;
const long interval = 5000; // Chu kỳ gửi 5 giây (5000ms)

void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Đang kết nối tới Wi-Fi: ");
  Serial.println(ssid);

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\n-> Wi-Fi đã kết nối thành công!");
  Serial.print("Địa chỉ IP của ESP32: ");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Đang kết nối tới MQTT Broker... ");
    // Tạo Client ID ngẫu nhiên để tránh xung đột với các máy khác trên broker công cộng
    String clientId = "ESP32_Client_B2_" + String(random(0xffff), HEX);
    
    if (client.connect(clientId.c_str())) {
      Serial.println("ĐÃ KẾT NỐI!");
    } else {
      Serial.print("Thất bại, mã lỗi rc=");
      Serial.print(client.state());
      Serial.println(". Thử lại sau 3 giây...");
      delay(3000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n--- BÀI 2: PUBLISH BẢN TIN DỮ LIỆU JSON LÊN MQTT BROKER ---");

  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // Kiểm tra thời gian chu kỳ 5 giây (Non-blocking với millis)
  unsigned long now = millis();
  if (now - lastMsg >= interval) {
    lastMsg = now;

    // 1. Giả lập giá trị cảm biến
    float temp = random(240, 350) / 10.0; // 24.0°C - 35.0°C
    float hum = random(500, 850) / 10.0;  // 50.0% - 85.0%
    unsigned long timestamp = millis() / 1000;

    // 2. Đóng gói vào JSON Document
    StaticJsonDocument<256> doc;
    doc["device_id"] = "ESP32_LIVING_ROOM";
    doc["temperature"] = temp;
    doc["humidity"] = hum;
    doc["timestamp"] = timestamp;

    // 3. Serialize chuỗi JSON
    char jsonBuffer[256];
    serializeJson(doc, jsonBuffer);

    // 4. Publish lên broker
    Serial.print("[Publish] Topic: ");
    Serial.print(pub_topic);
    Serial.print(" | Payload: ");
    Serial.println(jsonBuffer);

    bool success = client.publish(pub_topic, jsonBuffer);
    if (success) {
      Serial.println("-> Gửi bản tin JSON thành công!");
    } else {
      Serial.println("-> Lỗi gửi bản tin MQTT!");
    }
  }
}

