#include <WiFi.h>
#include <PubSubClient.h>

// ================= CẤU HÌNH THÔNG SỐ WI-FI & MQTT =================
const char* ssid        = "YOUR_WIFI_SSID";         // Thay bằng tên Wi-Fi của bạn
const char* password    = "YOUR_WIFI_PASSWORD";     // Thay bằng mật khẩu Wi-Fi
const char* mqtt_server = "broker.hivemq.com";
const int   mqtt_port   = 1883;
const char* sub_topic   = "home/living_room/control";

WiFiClient espClient;
PubSubClient client(espClient);

// Hàm Callback được gọi tự động khi có tin nhắn gửi tới Topic đã Subscribe
void callback(char* topic, byte* payload, unsigned int length) {
  Serial.println("\n-------------------------------------------");
  Serial.print("[Callback] Nhận tin nhắn từ Topic: ");
  Serial.println(topic);

  // Chuyển đổi mảng byte payload thành chuỗi ký tự String
  String message = "";
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }

  Serial.print("[Callback] Nội dung lệnh nhận được: ");
  Serial.println(message);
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
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
}

void reconnect() {
  while (!client.connected()) {
    Serial.print("Đang kết nối MQTT Broker... ");
    String clientId = "ESP32_Client_B3_" + String(random(0xffff), HEX);

    if (client.connect(clientId.c_str())) {
      Serial.println("ĐÃ KẾT NỐI!");
      
      // ĐĂNG KÝ (SUBSCRIBE) TOPIC NGAY KHI VỪA KẾT NỐI XONG
      client.subscribe(sub_topic);
      Serial.print("-> Đã subscribe thành công topic: ");
      Serial.println(sub_topic);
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
  Serial.println("\n--- BÀI 3: SUBSCRIBE TOPIC VÀ THIẾT LẬP CALLBACK CƠ BẢN ---");

  setup_wifi();

  // Thiết lập Server và đăng ký hàm Callback xử lý sự kiện nhận tin
  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) {
    reconnect();
  }
  // Hàm client.loop() là BẮT BUỘC để lắng nghe các bản tin đến từ broker
  client.loop();
}

