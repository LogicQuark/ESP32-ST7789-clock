#include <Wire.h>
#include <WiFiManager.h>
#include <TFT_eSPI.h>
#include <time.h>
#include "DHT.h"

#define DHTPIN 15
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

unsigned long lastDHTRead = 0;

TFT_eSPI tft = TFT_eSPI();
WiFiManager myWiFi;
struct tm tInfo;

char days[7][10] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };

byte previousHour = 24, previousMinute = 61, previousSecond = 61;
String previousWeekDay = "";
int previousRSSI = 0;
#define backgroundColor TFT_BLACK 

void setup() {
  Serial.begin(115200);
  dht.begin();
  tft.init();
  tft.setRotation(1);  // portrait orientation
  tft.fillScreen(backgroundColor);

  myWiFi.setAPCallback(showMessageNoConnection);
  myWiFi.autoConnect("ST7789_ESP", "ESP32_clock");

  configTzTime("EET-2EEST,M3.5.0,M10.5.0", "pool.ntp.org");

  tft.setTextDatum(MC_DATUM);  // center alignment

  // SSID display
  tft.setTextFont(2);
  tft.setTextColor(TFT_WHITE);
  tft.drawString(WiFi.SSID(), 70, 20);
}

void loop() {
  showChangesOnDisplay();
  showWiFiSignal();
}

void showChangesOnDisplay() {
  char hourChar[3], minChar[3], secChar[3], theDate[11];
  if (!getLocalTime(&tInfo)) return;

  // Hours + Minutes
  if (tInfo.tm_min != previousMinute || tInfo.tm_hour != previousHour) {
    tft.fillRect(60, 40, 150, 60, backgroundColor);
    sprintf(hourChar, "%02d", tInfo.tm_hour);
    sprintf(minChar, "%02d", tInfo.tm_min);
    tft.setTextColor(TFT_CYAN);
    tft.setTextFont(7);  // Big
    tft.drawString(String(hourChar) + ":" + String(minChar), 120, 75);
    previousMinute = tInfo.tm_min;
    previousHour = tInfo.tm_hour;
  }

  // Секунды
  if (tInfo.tm_sec != previousSecond) {
    // Очистить старые секунды
    tft.fillRect(200, 55, 40, 30, backgroundColor);  // Очистить область для секунд
    sprintf(secChar, "%02d", tInfo.tm_sec);
    tft.setTextColor(TFT_CYAN);
    tft.setTextFont(4);  // Smaller font
    tft.drawString(secChar, 220, 75);  // Рисуем новые секунды
    previousSecond = tInfo.tm_sec;
  }

  // Date and Day of Week
  if (previousWeekDay != days[tInfo.tm_wday]) {
    tft.fillRect(0, 110, 240, 50, backgroundColor);
    tft.setTextColor(TFT_GREEN);
    tft.setTextFont(4);
    tft.drawString(days[tInfo.tm_wday], 70, 140);

    tft.setTextColor(TFT_GREEN);
    strftime(theDate, sizeof(theDate), "%d-%m-%Y", &tInfo);
    tft.drawString(theDate, 170, 140);
    previousWeekDay = days[tInfo.tm_wday];
  }


  // DHT11 sensor data
  if (millis() - lastDHTRead > 2000) {  // renew every 2 seconds
    float h = dht.readHumidity();
    float t = dht.readTemperature();
    lastDHTRead = millis();

    if (!isnan(h) && !isnan(t)) {
      tft.fillRect(0, 190, 280, 50, backgroundColor);
      tft.setTextColor(TFT_CYAN, backgroundColor); // White text on black background
      tft.setTextFont(2);  // Set text size (adjust as needed)

      //Humidity
      tft.drawString("Humidity: " + String(h, 1) + "%", 90, 220);
      //Temperature
      tft.drawString("Temp: " + String(t, 1) + "C", 200, 220);
    }  
  }

}

void showWiFiSignal() {
  static int prevBars = -1;
  int rssi = WiFi.RSSI();
  int bars = constrain(map(rssi, -90, -30, 0, 4), 0, 4);

  if (bars != prevBars) {
    // Clear old
    tft.fillRect(5, 5, 40, 30, backgroundColor);

    // Draw signal bars
    for (int i = 0; i < 4; i++) {
      int x = 10 + i * 6;
      int h = 6 + i * 5;
      if (i < bars) {
        tft.fillRect(x, 30 - h, 4, h, TFT_GREEN);
      } else {
        tft.drawRect(x, 30 - h, 4, h, TFT_DARKGREY);
      }
    }
    prevBars = bars;
  }
}

void showMessageNoConnection(WiFiManager* wm) {
  tft.fillScreen(TFT_BLACK);
  tft.setTextColor(TFT_GREEN);
  tft.setTextFont(2);
  tft.setCursor(0, 40);
  tft.println(F("No WiFi connection"));
  tft.println(F("Connect to ST7789_ESP"));
  tft.println(F("using password: ESP32_clock"));
  tft.println(F("Then open 192.168.4.1 to setup network"));
}


