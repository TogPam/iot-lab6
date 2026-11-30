#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>

// ================= CẤU HÌNH THÔNG SỐ WI-FI & MQTT =================
const char* ssid        = "YOUR_WIFI_SSID";
const char* password    = "YOUR_WIFI_PASSWORD";
const char* mqtt_server = "broker.hivemq.com";
const int   mqtt_port   = 1883;

// Topic lắng nghe lệnh điều khiển đa thiết bị
const char* control_topic = "home/devices/cmd";

// Định nghĩa chân GPIO cho 2 thiết bị độc lập
const int LIGHT_PIN = 2;   // Thiết bị 1: Đèn (LED tích hợp GPIO 2)
const int FAN_PIN   = 4;   // Thiết bị 2: Quạt (GPIO 4 nối Relay/LED thứ 2)

WiFiClient espClient;
PubSubClient client(espClient);

// Trạng thái hiện tại của thiết bị
bool lightState = false;
int fanSpeed = 0; // 0: OFF, 1: Nhẹ, 2: Vừa, 3: Mạnh

void callback(char* topic, byte* payload, unsigned int length) {
  Serial.println("\n===========================================");
  Serial.print("[NHẬN LỆNH] Topic: ");
  Serial.println(topic);

  // 1. Giải mã JSON nhận được
  StaticJsonDocument<256> doc;
  DeserializationError err = deserializeJson(doc, payload, length);

  if (err) {
    Serial.print("-> Lỗi phân tích cú pháp JSON: ");
    Serial.println(err.c_str());
    return;
  }

  // 2. Trích xuất mục tiêu (target)
  const char* target = doc["target"];
  if (target == nullptr) {
    Serial.println("-> Cảnh báo: Lệnh thiếu trường 'target'!");
    return;
  }

  // 3. Phân luồng điều khiển cho từng thiết bị

  // --- NHÁNH 1: ĐIỀU KHIỂN ĐÈN (LIGHT) ---
  if (strcmp(target, "light") == 0) {
    const char* action = doc["action"];
    if (action != nullptr) {
      if (strcmp(action, "toggle") == 0) {
        // Đảo trạng thái đèn hiện tại
        lightState = !lightState;
        digitalWrite(LIGHT_PIN, lightState ? HIGH : LOW);
        Serial.print("-> [ĐÈN] Lệnh Toggle: Trạng thái mới là ");
        Serial.println(lightState ? "BẬT (ON)" : "TẮT (OFF)");
      } else if (strcmp(action, "ON") == 0) {
        lightState = true;
        digitalWrite(LIGHT_PIN, HIGH);
        Serial.println("-> [ĐÈN] Lệnh BẬT (ON)");
      } else if (strcmp(action, "OFF") == 0) {
        lightState = false;
        digitalWrite(LIGHT_PIN, LOW);
        Serial.println("-> [ĐÈN] Lệnh TẮT (OFF)");
      }
    }
  }

  // --- NHÁNH 2: ĐIỀU KHIỂN QUẠT (FAN) ---
  else if (strcmp(target, "fan") == 0) {
    // Trường hợp nhận lệnh 'action' (ON/OFF)
    if (doc.containsKey("action")) {
      const char* action = doc["action"];
      if (strcmp(action, "ON") == 0) {
        fanSpeed = 1;
        digitalWrite(FAN_PIN, HIGH);
        Serial.println("-> [QUẠT] Lệnh BẬT (ON) - Mức 1");
      } else if (strcmp(action, "OFF") == 0) {
        fanSpeed = 0;
        digitalWrite(FAN_PIN, LOW);
        Serial.println("-> [QUẠT] Lệnh TẮT (OFF)");
      }
    }
    // Trường hợp nhận lệnh cấp độ tốc độ: {"target": "fan", "speed": 2}
    else if (doc.containsKey("speed")) {
      fanSpeed = doc["speed"].as<int>();
      if (fanSpeed > 0) {
        digitalWrite(FAN_PIN, HIGH);
        Serial.print("-> [QUẠT] Thiết lập tốc độ: Mức ");
        Serial.println(fanSpeed);
      } else {
        fanSpeed = 0;
        digitalWrite(FAN_PIN, LOW);
        Serial.println("-> [QUẠT] Tốc độ 0 -> TẮT QUẠT");
      }
    }
  } 
  else {
    Serial.print("-> Thiết bị không xác định: ");
    Serial.println(target);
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
    String clientId = "ESP32_MultiDev_" + String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.println("ĐÃ KẾT NỐI!");
      client.subscribe(control_topic);
      Serial.print("-> Đã subscribe topic điều khiển đa thiết bị: ");
      Serial.println(control_topic);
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
  Serial.println("\n--- BÀI VN 2: HỆ THỐNG ĐIỀU KHIỂN ĐA THIẾT BỊ TỪ XA QUA JSON ---");

  // Khởi tạo các chân điều khiển phần cứng
  pinMode(LIGHT_PIN, OUTPUT);
  pinMode(FAN_PIN, OUTPUT);
  digitalWrite(LIGHT_PIN, LOW);
  digitalWrite(FAN_PIN, LOW);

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

