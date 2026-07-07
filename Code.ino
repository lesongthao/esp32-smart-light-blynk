// Định nghĩa thông tin Blynk Template
#define BLYNK_TEMPLATE_ID "TMPL6ymEeaGm7"
#define BLYNK_TEMPLATE_NAME "esp32"
#define BLYNK_AUTH_TOKEN "YOUR_BLYNK_AUTH_TOKEN"

// Bao gồm các thư viện cần thiết
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <RTClib.h>
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

// Thay thế bằng thông tin Wi-Fi của bạn
const char* ssid = "Wokwi-GUEST";
const char* password = "";

// Khởi tạo LCD với địa chỉ I2C 0x27, kích thước 16x2
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Khởi tạo RTC
RTC_DS1307 rtc;

// Định nghĩa chân kết nối
const int ldrPin = 34;      // GPIO34 - chân đọc LDR (analog)
const int ledPin = 2;       // GPIO2 - chân điều khiển LED
const int relayPin = 16;    // GPIO16 - chân điều khiển Relay

// Ngưỡng ánh sáng (20 lux) để điều khiển LED và Relay
const int ldrThreshold = 20;

// Biến trạng thái auto và trạng thái LED
bool cheDoTuDong = true;               // Trạng thái chế độ Tự Động
bool trangThaiLED = false;             // Trạng thái LED

// Khởi tạo đối tượng BlynkTimer
BlynkTimer timer;

// Hàm gửi dữ liệu đến Blynk
void guiDuLieuSensor() {
  // Đọc thời gian hiện tại từ RTC
  DateTime now = rtc.now();

  // Đọc giá trị từ LDR
  int giaTriLDR = analogRead(ldrPin);

  // Chuyển đổi giá trị LDR thành giá trị lux (giả định)
  int giaTriLux = map(giaTriLDR, 0, 4095, 0, 150);

  // Gửi dữ liệu thời gian và LDR đến Blynk
  Blynk.virtualWrite(V0, now.hour());     // Hiển thị giờ
  Blynk.virtualWrite(V2, now.minute());   // Hiển thị phút
  Blynk.virtualWrite(V4, giaTriLux);      // Hiển thị giá trị ánh sáng (lux)

  // Gửi trạng thái LED
  Blynk.virtualWrite(V3, trangThaiLED ? 1 : 0);

  // Gửi dữ liệu đến Serial Monitor để kiểm tra
  Serial.print(now.hour());
  Serial.print(" Giờ ");
  Serial.print(now.minute());
  Serial.print(" Phút ");
  Serial.print(" Độ Sáng: ");
  Serial.print(giaTriLux);
  Serial.print(" LED: ");
  Serial.println(trangThaiLED ? "Bật" : "Tắt");
}

// Hàm cập nhật trạng thái LED và Relay dựa trên chế độ tự động
void capNhatTrangThaiDen() {
  // Đọc thời gian hiện tại từ RTC
  DateTime now = rtc.now();

  // Đọc giá trị từ LDR
  int giaTriLDR = analogRead(ldrPin);
  int giaTriLux = map(giaTriLDR, 0, 4095, 0, 150);  // Chuyển đổi giá trị sang lux

  // Điều khiển đèn trong chế độ Tự Động
  if (cheDoTuDong) {
    // Xác định khung giờ bật tắt đèn: từ 18:30 đến 05:30
    bool trongKhungGioAuto = false;
    if ((now.hour() > 18) || 
        (now.hour() == 18 && now.minute() >= 30) || 
        (now.hour() < 5) || 
        (now.hour() == 5 && now.minute() <= 30)) {
      trongKhungGioAuto = true;
    }

    // Điều khiển LED dựa trên khung giờ và giá trị lux
    if (trongKhungGioAuto) {
      // Bật đèn trong khung giờ Auto
      trangThaiLED = true;
    }
    else {
      // Bên ngoài khung giờ Auto
      if (giaTriLux <= ldrThreshold) {
        trangThaiLED = true;    // Bật LED nếu lux <= 20
      }
      else {
        trangThaiLED = false;   // Tắt LED nếu lux > 20
      }
    }

    // Cập nhật trạng thái LED và Relay
    digitalWrite(ledPin, trangThaiLED ? HIGH : LOW);
    digitalWrite(relayPin, trangThaiLED ? HIGH : LOW);
  }
}

// Blynk Button: Điều khiển chế độ Tự Động (V1)
BLYNK_WRITE(V1) {
  int trangThaiAuto = param.asInt(); // Lấy giá trị từ Blynk (0 hoặc 1)
  cheDoTuDong = (trangThaiAuto == 1); // Cập nhật trạng thái Tự Động

  if (cheDoTuDong) {
    // Khi Auto được bật, đảm bảo LED được điều khiển theo Auto
    capNhatTrangThaiDen();
  }
}

// Blynk Button: Điều khiển đèn LED thủ công (V3)
BLYNK_WRITE(V3) {
  int dieuKhienLED = param.asInt(); // Lấy giá trị từ Blynk (0 hoặc 1)
  
  // Khi người dùng điều khiển LED thủ công, tắt chế độ Auto
  if (cheDoTuDong) {
    cheDoTuDong = false; // Tắt chế độ Tự Động
    Blynk.virtualWrite(V1, 0); // Cập nhật chế độ Auto trên Blynk thành OFF
  }

  trangThaiLED = (dieuKhienLED == 1);  // Cập nhật trạng thái LED dựa trên công tắc

  // Cập nhật trạng thái LED và Relay
  digitalWrite(ledPin, trangThaiLED ? HIGH : LOW);
  digitalWrite(relayPin, trangThaiLED ? HIGH : LOW);
}

void setup() {
  // Khởi động Serial Monitor
  Serial.begin(115200);

  // Khởi động LCD
  lcd.init();
  lcd.backlight();

  // Khởi động RTC
  if (!rtc.begin()) {
    lcd.print("Khong tim thay RTC");
    while (1);
  }

  // Nếu RTC chưa được thiết lập, thiết lập thời gian hiện tại
  if (!rtc.isrunning()) {
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }

  // Thiết lập chế độ cho các chân
  pinMode(ledPin, OUTPUT);
  pinMode(relayPin, OUTPUT);

  // Tắt LED và Relay ban đầu
  digitalWrite(ledPin, LOW);
  digitalWrite(relayPin, LOW);

  // Kết nối Wi-Fi và Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, password);

  // Thiết lập các hàm gọi định kỳ
  timer.setInterval(1000L, guiDuLieuSensor);      // Gửi dữ liệu mỗi giây
  timer.setInterval(1000L, capNhatTrangThaiDen);  // Cập nhật trạng thái đèn mỗi giây
}

void loop() {
  // Yêu cầu Blynk xử lý các sự kiện
  Blynk.run();

  // Xử lý các hàm định kỳ
  timer.run();

  // Hiển thị thời gian và giá trị LDR trên LCD mà không nhấp nháy
  DateTime now = rtc.now();
  int giaTriLDR = analogRead(ldrPin);
  int giaTriLux = map(giaTriLDR, 0, 4095, 0, 150);

  // Hiển thị thời gian
  lcd.setCursor(0, 0);
  lcd.print("TIME: ");
  if (now.hour() < 10) lcd.print("0");
  lcd.print(now.hour());
  lcd.print(":");
  if (now.minute() < 10) lcd.print("0");
  lcd.print(now.minute());

  // Hiển thị giá trị LDR và trạng thái LED
  lcd.setCursor(0, 1);
  lcd.print("LDR:");
  lcd.print(giaTriLux);
  lcd.print("  LED:");
  lcd.print(trangThaiLED ? "ON   " : "OFF  ");
}
