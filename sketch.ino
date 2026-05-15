#include <Wire.h> // I2C haberleşmesi için gerekli kütüphane
#include <LiquidCrystal_I2C.h> // LCD ekran kontrol kütüphanesi
#include <DHT.h> // DHT sensörü için gerekli kütüphane

// Pin Tanımlamaları
#define DHTPIN 15 // DHT22 sensörünün bağlı olduğu pin 
#define DHTTYPE DHT22 // Sensör tipi DHT22 
#define LDR_PIN 34 // LDR sensörünün bağlı olduğu analog pin 
#define BUTTON_PIN 18 // Ekran süresini değiştiren buton pini 
#define RGB_R 25 // RGB LED Kırmızı pin 
#define RGB_G 26 // RGB LED Yeşil pin 
#define RGB_B 27 // RGB LED Mavi pin 

// Nesne Tanımlamaları
DHT dht(DHTPIN, DHTTYPE); 
LiquidCrystal_I2C lcd(0x27, 16, 2); // LCD adresi 0x27 olan 16x2 ekran 

// Değişkenler
unsigned long lastLCDChange = 0; 
unsigned long lastSerialUpdate = 0; 
int lcdInterval = 2000; // Varsayılan ekran süresi 2 sn 
int currentScreen = 0; // Round Robin sırası 
bool lastButtonState = HIGH;

void setup() {
  Serial.begin(115200); 
  dht.begin(); 
  lcd.init(); 
  lcd.backlight(); 
  
  pinMode(BUTTON_PIN, INPUT_PULLUP); // Dahili pull-up aktif edildi 
  pinMode(RGB_R, OUTPUT); 
  pinMode(RGB_G, OUTPUT); 
  pinMode(RGB_B, OUTPUT);
}

void loop() {
  unsigned long currentMillis = millis(); // Millis kullanımı 

  // Buton Kontrolü
  bool buttonState = digitalRead(BUTTON_PIN);
  if (buttonState == LOW && lastButtonState == HIGH) {
    lcdInterval = (lcdInterval == 2000) ? 4000 : 2000; // 2sn/4sn geçişi 
    Serial.print("LCD suresi degistirildi: "); 
    Serial.print(lcdInterval / 1000); Serial.println(" sn"); 
  }
  lastButtonState = buttonState;

  // Veri Okuma
  float h = dht.readHumidity(); 
  float t = dht.readTemperature();
  int ldrRaw = analogRead(LDR_PIN);
  float lux = map(ldrRaw, 4095, 0, 0, 1000); 

  // Seri Monitör Çıktısı (3 saniyede bir)
  if (currentMillis - lastSerialUpdate >= 3000) { // [cite: 45]
    Serial.print("Nem: "); Serial.print(h); Serial.print("% || ");
    Serial.print("Sicaklik: "); Serial.print(t); Serial.print("°C || ");
    Serial.print("Isik: "); Serial.print(lux); Serial.println(" lux"); 
    lastSerialUpdate = currentMillis;
  }

  // RGB LED Mantığı
  if (lux < 10) { 
    setColor(0, 0, 255); // Karanlık: Mavi 
  } else if (lux >= 200) { 
    if (t < 0) setColor(0, 150, 255); // Çok Düşük: Açık Mavi 
    else if (t >= 0 && t <= 30) setColor(0, 255, 0); // Normal: Yeşil 
    else if (t > 30) setColor(255, 165, 0); // Yüksek: Turuncu
  }

  // Round Robin LCD Geçişi
  if (currentMillis - lastLCDChange >= lcdInterval) {
    currentScreen = (currentScreen + 1) % 3;
    lcd.clear();
    lcd.setCursor(15, 0); lcd.print(lcdInterval / 1000); 
    
    if (currentScreen == 0) { // Nem Ekranı
      lcd.setCursor(0, 0); lcd.print("NEM");
      lcd.setCursor(0, 1); lcd.print(h); 
      lcd.print(h <= 60 ? " LOW" : " HIGH"); 
    } 
    else if (currentScreen == 1) { // Sıcaklık Ekranı
      lcd.setCursor(0, 0); lcd.print("SICAKLIK");
      lcd.setCursor(0, 1); lcd.print(t); 
      if (t < 0) lcd.print(" VERY LOW"); 
      else if (t <= 30) lcd.print(" NORMAL"); 
      else lcd.print(" HIGH"); 
    }
    else if (currentScreen == 2) { // Işık Ekranı
      lcd.setCursor(0, 0); lcd.print("ISIK");
      lcd.setCursor(0, 1); lcd.print(lux < 10 ? "Karanlık" : "AYDINLIK"); 
    }
    lastLCDChange = currentMillis;
  }
}

void setColor(int r, int g, int b) {
  analogWrite(RGB_R, r);
  analogWrite(RGB_G, g);
  analogWrite(RGB_B, b);
}