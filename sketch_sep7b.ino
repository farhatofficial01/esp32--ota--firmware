#include <WiFi.h>
#include <HTTPClient.h>
#include <Update.h>
#include <Firebase_ESP_Client.h>
#include "addons/TokenHelper.h"
#include "addons/RTDBHelper.h"

// Wi-Fi
#define WIFI_SSID "Infinix"
#define WIFI_PASSWORD "lonelone"

// Firebase
#define API_KEY "AIzaSyDEvC6CenhQBTT865tJvCnMOikpW_Ca0-E"
#define DATABASE_URL "https://ota---trial-default-rtdb.asia-southeast1.firebasedatabase.app/"

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

#define LED1 16
#define LED2 17

String firmwareURL = "";
String currentVersion = "2.0";   // <-- v2 firmware version

void setup() {
  Serial.begin(115200);

  pinMode(LED1, OUTPUT);
  pinMode(LED2, OUTPUT);

  digitalWrite(LED1, LOW);   // LED1 OFF
  digitalWrite(LED2, HIGH);  // LED2 ON

  // Connect WiFi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nConnected to WiFi");

  // Firebase setup with Anonymous Auth
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  auth.user.email = "";
  auth.user.password = "";
  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
}

void loop() {
  // Still keep OTA update enabled for next versions
  static unsigned long lastCheck = 0;
  if (millis() - lastCheck > 30000) {
    lastCheck = millis();
    checkForUpdate();
  }
}

void checkForUpdate() {
  if (Firebase.RTDB.getString(&fbdo, "/firmware/url")) {
    firmwareURL = fbdo.stringData();
    Serial.println("Firmware URL: " + firmwareURL);

    if (Firebase.RTDB.getString(&fbdo, "/firmware/version")) {
      String newVersion = fbdo.stringData();
      Serial.println("New Version: " + newVersion);

      if (newVersion != currentVersion) {
        Serial.println("New firmware available! Updating...");
        performOTA(firmwareURL);
      }
    }
  } else {
    Serial.println("Failed to get firmware info: " + fbdo.errorReason());
  }
}

void performOTA(String url) {
  WiFiClient client;
  HTTPClient http;

  Serial.println("Downloading firmware from: " + url);
  if (http.begin(client, url)) {
    int httpCode = http.GET();
    if (httpCode == HTTP_CODE_OK) {
      int contentLength = http.getSize();
      WiFiClient *stream = http.getStreamPtr();

      if (!Update.begin(contentLength)) {
        Serial.println("Not enough space for OTA");
        return;
      }

      size_t written = Update.writeStream(*stream);
      if (written == contentLength) {
        Serial.println("OTA written successfully");
      } else {
        Serial.println("OTA write failed");
        return;
      }

      if (Update.end()) {
        if (Update.isFinished()) {
          Serial.println("Update complete! Rebooting...");
          ESP.restart();
        } else {
          Serial.println("Update not finished");
        }
      } else {
        Serial.println("Update error: " + String(Update.getError()));
      }
    }
    http.end();
  }
}

