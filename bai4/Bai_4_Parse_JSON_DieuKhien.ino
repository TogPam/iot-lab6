#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// ================= CẤU HÌNH THÔNG SỐ =================
const char* ssid        = "YOUR_WIFI_SSID";         // Thay bằng tên Wi-Fi của bạn
const char* password    = "YOUR_WIFI_PASSWORD";     // Thay bằng mật khẩu Wi-Fi
const char* mqtt_server = "broker.hivemq.com";
const int   mqtt_port   = 1883;
const char* sub_topic   = "home/living_room/control";

// Chân GPIO điều khiển Relay / LED (GPIO 2 là LED tích hợp trên hầu hết board ESP32)
const int RELAY_PIN = 2; 

WiFiClient espClient;
PubSubClient client(espClient);

// Hàm Callback nhận bản tin và Parse JSON
void callback(char* topic, byte* payload, unsigned int length) {
  Serial.println("\n-------------------------------------------");
  Serial.print("[Callback] Nhận dữ liệu từ Topic: ");
  Serial.println(topic);

  // 1. Giải mã (deserialize) chuỗi JSON trực tiếp từ payload
  StaticJsonDocument<256> doc;
  DeserializationError error = deserializeJson(doc, payload, length);

  if (error) {
    Serial.print("-> Lỗi giải mã JSON: ");
    Serial.println(error.c_str());
    return;
  }

  // 2. Trích xuất các trường dữ liệu
  const char* device = doc["device"];
  const char* state  = doc["state"];

  Serial.print("-> Đã giải mã JSON thành công:");
  Serial.print(" [device = ");
  Serial.print(device ? device : "NULL");
  Serial.print(", state = ");
  Serial.print(state ? state : "NULL");
  Serial.println("]");

  // 3. Thực hiện câu lệnh điều kiện điều khiển phần cứng
  if (device != nullptr && state != nullptr) {
    if (strcmp(device, "relay_1") == 0) {
      if (strcmp(state, "ON") == 0) {
        digitalWrite(RELAY_PIN, HIGH); // Bật Relay / Sáng LED
        Serial.println("==> TRẠNG THÁI PHẦN CỨNG: BẬT RELAY 1 (HIGH)");
      } else if (strcmp(state, "OFF") == 0) {
        digitalWrite(RELAY_PIN, LOW);  // Tắt Relay / Tắt LED
        Serial.println("==> TRẠNG THÁI PHẦN CỨNG: TẮT RELAY 1 (LOW)");
      } else {
        Serial.println("-> Cảnh báo: Trạng thái 'state' không hợp lệ (chỉ nhận 'ON' hoặc 'OFF')");
      }
    } else {
      Serial.println("-> Cảnh báo: Tên 'device' không khớp với 'relay_1'");
    }
  }
  Serial.println("-------------------------------------------");
}

void setup_wifi() {
  delay(10);
  Serial.println();
  Serial.print("Đang kết nối Wi-Fi: ");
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
    String clientId = "ESP32_Client_B4_" + String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.println("ĐÃ KẾT NỐI!");
      client.subscribe(sub_topic);
      Serial.print("-> Đã subscribe topic điều khiển: ");
      Serial.println(sub_topic);
    } else {
      Serial.print("Thất bại, rc=");
      Serial.print(client.state());
      Serial.println(". Thử lại sau 3 giây...");
      delay(3000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n--- BÀI 4: GIẢI MÃ LỆNH JSON TỪ XA ĐIỀU KHIỂN THIẾT BỊ ---");

  // Cấu hình chân GPIO điều khiển
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW); // Mặc định ban đầu tắt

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

