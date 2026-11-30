#include <Arduino.h>
#include <ArduinoJson.h>

void setup() {
  // Khởi tạo cổng Serial giao tiếp với máy tính baudrate 115200
  Serial.begin(115200);
  delay(1000); // Chờ Serial ổn định

  Serial.println("\n--- BÀI 1: TẠO VÀ CẤU TRÚC HÓA DỮ LIỆU JSON TRÊN ESP32 ---");

  // 1. Khởi tạo đối tượng JSON Document (200 bytes bộ đệm là đủ cho bản tin nhỏ)
  StaticJsonDocument<256> doc;

  // 2. Gán các trường dữ liệu theo yêu cầu đề bài
  doc["device_id"] = "ESP32_LAB6_01";
  doc["temperature"] = 28.75;
  doc["humidity"] = 65.2;
  doc["timestamp"] = 1718000000; // Giả lập timestamp Unix

  // 3. Serialize thành chuỗi JSON dạng nén (Minified) để truyền qua mạng
  String jsonCompact;
  serializeJson(doc, jsonCompact);
  Serial.println("[1] Chuỗi JSON đóng gói (Compact):");
  Serial.println(jsonCompact);

  // 4. Serialize dạng đẹp (Pretty) để đọc và debug trên Serial Monitor
  Serial.println("\n[2] Chuỗi JSON định dạng đẹp (Pretty Print):");
  serializeJsonPretty(doc, Serial);
  Serial.println();

  // 5. Kiểm tra tính hợp lệ của chuỗi JSON bằng cách giải mã (deserialize) ngược lại
  Serial.println("\n[3] Kiểm tra tính hợp lệ của chuỗi JSON vừa tạo:");
  StaticJsonDocument<256> testDoc;
  DeserializationError error = deserializeJson(testDoc, jsonCompact);

  if (error) {
    Serial.print("-> Thất bại: Chuỗi JSON không hợp lệ! Lỗi: ");
    Serial.println(error.c_str());
  } else {
    Serial.println("-> Thành công: Chuỗi JSON hoàn toàn hợp lệ.");
    Serial.print("   - Đọc lại device_id: ");
    Serial.println(testDoc["device_id"].as<const char*>());
    Serial.print("   - Đọc lại temperature: ");
    Serial.println(testDoc["temperature"].as<float>());
    Serial.print("   - Đọc lại humidity: ");
    Serial.println(testDoc["humidity"].as<float>());
    Serial.print("   - Đọc lại timestamp: ");
    Serial.println(testDoc["timestamp"].as<unsigned long>());
  }
}

void loop() {
  // Bài 1 chỉ cần chạy kiểm tra một lần trong setup()
}


