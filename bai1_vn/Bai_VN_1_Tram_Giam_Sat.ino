#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <DHT.h>

// ================= CẤU HÌNH THÔNG SỐ PHẦN CỨNG & MẠNG =================
const char* ssid        = "YOUR_WIFI_SSID";         // Thay bằng tên Wi-Fi của bạn
const char* password    = "YOUR_WIFI_PASSWORD";     // Thay bằng mật khẩu Wi-Fi
const char* mqtt_server = "broker.hivemq.com";
const int   mqtt_port   = 1883;

// Topic riêng theo yêu cầu đề bài
const char* pub_topic   = "vnhome/sensor/data";

// Định nghĩa chân cảm biến
#define DHTPIN  4         // Chân dữ liệu DHT11/DHT22 nối GPIO 4
#define DHTTYPE DHT11     // Đổi thành DHT22 nếu bạn dùng DHT22
#define LDRPIN  34        // Chân Analog ADC đọc Quang trở (GPIO 34)

DHT dht(DHTPIN, DHTTYPE);
WiFiClient espClient;
PubSubClient client(espClient);

unsigned long lastSend = 0;
const long sendInterval = 10000; // Chu kỳ gửi 10 giây (10000ms)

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
  Serial.print("IP ESP32: ");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Đang kết nối MQTT Broker... ");
    String clientId = "ESP32_Station_" + String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.println("ĐÃ KẾT NỐI!");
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
  Serial.println("\n--- BÀI VN 1: TRẠM GIÁM SÁT MÔI TRƯỜNG THÔNG MINH GỬI JSON ---");

  // Khởi động cảm biến DHT
  dht.begin();

  // Chân Analog ADC ESP32 cấu hình độ phân giải 12-bit (0 - 4095)
  analogReadResolution(12);

  setup_wifi();
  client.setServer(mqtt_server, mqtt_port);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  unsigned long now = millis();
  if (now - lastSend >= sendInterval) {
    lastSend = now;

    // 1. Đọc dữ liệu từ DHT
    float temp = dht.readTemperature();
    float hum  = dht.readHumidity();

    // Kiểm tra nếu cảm biến chưa cắm hoặc lỗi đọc -> Gán giá trị giả lập fallback để không bị crash
    if (isnan(temp) || isnan(hum)) {
      Serial.println("[CẢNH BÁO] Không đọc được cảm biến DHT! Sử dụng giá trị giả lập kiểm thử.");
      temp = 29.5;
      hum  = 72.0;
    }

    // 2. Đọc giá trị quang trở LDR từ chân Analog GPIO 34
    int lightRaw = analogRead(LDRPIN);

    // 3. Đọc cường độ tín hiệu Wi-Fi (RSSI tính bằng dBm)
    int32_t rssi = WiFi.RSSI();

    // 4. Đóng gói vào chuỗi JSON chuẩn hóa
    StaticJsonDocument<256> doc;
    doc["temperature"] = serialized(String(temp, 1)); // Lấy 1 chữ số thập phân
    doc["humidity"]    = serialized(String(hum, 1));
    doc["light"]       = lightRaw;
    doc["rssi"]        = rssi;

    char jsonBuffer[256];
    serializeJson(doc, jsonBuffer);

    // 5. In ra Serial Monitor kiểm tra
    Serial.println("\n[BẢN TIN 10 GIÂY]");
    Serial.print("Publish Topic: ");
    Serial.println(pub_topic);
    Serial.print("JSON Payload : ");
    Serial.println(jsonBuffer);

    // 6. Gửi lên MQTT Broker
    bool ok = client.publish(pub_topic, jsonBuffer);
    if (ok) {
      Serial.println("-> Bản tin đã được gửi lên Broker thành công!");
    } else {
      Serial.println("-> Gửi thất bại!");
    }
  }
}

