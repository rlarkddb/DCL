#include <ESP8266WiFi.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <time.h>

// 1. 와이파이 설정 (비밀번호만 본인 것으로 수정)
const char* ssid = "403CLASS";
const char* password = "403CLASS";

// 2. 핀 번호 설정 (배선 기준)
#define DHTPIN D5
#define DHTTYPE DHT11
#define BUZZER_PIN D6

// LCD 주소가 0x27에서 안 나오면 0x3F로 변경
LiquidCrystal_I2C lcd(0x27, 16, 2);
DHT dht(DHTPIN, DHTTYPE);

unsigned long lastDhtRead = 0;
float temperature = 0.0;
float humidity = 0.0;
bool dhtValid = false;

void beep(int durationMs) {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(durationMs);
  digitalWrite(BUZZER_PIN, LOW);
}

void setup() {
  Serial.begin(115200);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  // I2C LCD 초기화 (SDA = D2, SCL = D1)
  Wire.begin(D2, D1);
  lcd.init();
  lcd.backlight();
  dht.begin();

  // 부저 부팅 알림음 (배선 정상 확인용)
  beep(150);

  // 와이파이 연결
  lcd.setCursor(0, 0);
  lcd.print("WiFi Connecting");
  Serial.print("Connecting to ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);
  int dotCol = 0;
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    lcd.setCursor(dotCol % 16, 1);
    lcd.print(".");
    dotCol++;
  }

  Serial.println("\nWiFi Connected!");
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());

  // 한국 표준시(KST = UTC+9) NTP 서버 동기화
  configTime(9 * 3600, 0, "pool.ntp.org", "time.nist.gov");

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Time Syncing...");

  int retry = 0;
  while (time(nullptr) < 100000 && retry < 20) {
    delay(500);
    retry++;
  }

  beep(100);
  delay(80);
  beep(100);
  lcd.clear();
}

void loop() {
  unsigned long nowMs = millis();

  // DHT11 센서는 2초마다 한 번씩 읽기 (과부하 방지)
  if (nowMs - lastDhtRead >= 2000 || lastDhtRead == 0) {
    lastDhtRead = nowMs;
    float h = dht.readHumidity();
    float t = dht.readTemperature();

    if (!isnan(h) && !isnan(t)) {
      humidity = h;
      temperature = t;
      dhtValid = true;
      Serial.printf("온도: %.1f C | 습도: %.1f %%\n", temperature, humidity);
    } else {
      dhtValid = false;
      Serial.println("DHT11 센서 읽기 실패 (D5 배선 및 전원 확인)");
    }
  }

  // 첫째 줄: 현재 날짜 및 시간 출력 (MM/DD HH:MM:SS)
  time_t now = time(nullptr);
  struct tm* tInfo = localtime(&now);
  char timeLine[17];
  snprintf(timeLine, sizeof(timeLine), "%02d/%02d %02d:%02d:%02d  ",
           tInfo->tm_mon + 1, tInfo->tm_mday,
           tInfo->tm_hour, tInfo->tm_min, tInfo->tm_sec);

  lcd.setCursor(0, 0);
  lcd.print(timeLine);

  // 둘째 줄: 온도 및 습도 출력
  char sensorLine[17];
  if (dhtValid) {
    snprintf(sensorLine, sizeof(sensorLine), "T:%.1fC H:%.1f%%  ", temperature, humidity);
  } else {
    snprintf(sensorLine, sizeof(sensorLine), "DHT11 Error     ");
  }

  lcd.setCursor(0, 1);
  lcd.print(sensorLine);

  delay(500);
}