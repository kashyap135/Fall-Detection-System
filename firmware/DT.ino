#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <Adafruit_ADXL345_U.h>
#include <HTTPClient.h>
#include <base64.h>
#include "html.h"

#include <TinyGPS++.h>
#include <SoftwareSerial.h>  // For GPS (optional on some ESP32 boards)

// WiFi credentials
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// Twilio credentials
const char* twilio_sid = "YOUR_TWILIO_SID";
const char* twilio_auth  = "YOUR_TWILIO_AUTH_TOKEN";
String from_number      = "YOUR_TWILIO_NUMBER";  // Twilio phone number
String to_number        = "YOUR_RECIPIENT_NUMBER";  // Your mobile number
// Web server
WebServer server(80);

// ADXL345
Adafruit_ADXL345_Unified accel = Adafruit_ADXL345_Unified(12345);

// GPS
TinyGPSPlus gps;
SoftwareSerial gpsSerial(16, 17); // RX, TX — connect TX of GPS to GPIO16 and RX to GPIO17

// Fall detection logic
bool fallDetected = false;
unsigned long lastFallTime = 0;
const unsigned long FALL_COOLDOWN = 30000;

// Reset button pin
const int RESET_BUTTON_PIN = 5; // Connect reset button to GPIO5

float roll = 0.0, pitch = 0.0, yaw = 0.0;

void calculateAngles(float x, float y, float z) {
  roll = atan2(y, z) * 180.0 / PI;
  pitch = atan2(-x, sqrt(y * y + z * z)) * 180.0 / PI;
  yaw = atan2(z, sqrt(x * x + y * y)) * 180.0 / PI;
}

float calculateAccelMagnitude(float x, float y, float z) {
  return sqrt(x * x + y * y + z * z);
}

String getLocationString() {
  String loc = "Location not available";
  if (gps.location.isValid()) {
    loc = "Lat: " + String(gps.location.lat(), 6) + 
          ", Lon: " + String(gps.location.lng(), 6);
  }
  return loc;
}

void sendTwilioSMS(String message) {
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    String url = "https://api.twilio.com/2010-04-01/Accounts/" + String(twilio_sid) + "/Messages.json";
    http.begin(url);

    String auth = base64::encode(String(twilio_sid) + ":" + twilio_auth);
    http.addHeader("Authorization", "Basic " + auth);
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");

    String postData = "To=" + String(to_number) + "&From=" + String(from_number) + "&Body=" + message;
    int responseCode = http.POST(postData);

    if (responseCode == 201) {
      Serial.println("✅ SMS sent");
    } else {
      Serial.println("❌ SMS failed. Code: " + String(responseCode));
    }
    http.end();
  }
}
void sendFallAlert(String latitude, String longitude) {
  String mapsLink = "https://www.google.com/maps/search/?api=1&query=" + latitude + "," + longitude;
  String smsMessage = "⚠️ Fall Detected!\n📍 Location:\n" + mapsLink;
  
  // Replace this with your SMS sending command
  sendTwilioSMS(smsMessage);

}

void checkForFall() {
  sensors_event_t event;
  accel.getEvent(&event);

  float accelX = abs(event.acceleration.x);
  float accelY = abs(event.acceleration.y);
  float accelZ = abs(event.acceleration.z);

  float accelMag = calculateAccelMagnitude(accelX, accelY, accelZ);

  bool impact = accelMag > 8.0;  // Only very sudden impact triggers this
  bool dropDetected = accelZ < 3.0;  // Drop in Z axis means falling or freefall

  if (impact && dropDetected && !fallDetected && millis() - lastFallTime > FALL_COOLDOWN) {
    fallDetected = true;
    lastFallTime = millis();

    String location = getLocationString();
    String message = "🚨 Fall Detected!\nAccel: " + String(accelMag, 1) + "g\n" + location;

    sendTwilioSMS(message);
  }

  // Reset only after cooldown and low movement
  if (fallDetected && millis() - lastFallTime > FALL_COOLDOWN) {
    if (accelMag < 2.0) {
      fallDetected = false;
    }
  }
}



float calculateVariance(float values[], int size) {
  float sum = 0.0, mean, variance = 0.0;
  
  // Calculate mean
  for (int i = 0; i < size; i++) {
    sum += values[i];
  }
  mean = sum / size;
  
  // Calculate variance
  for (int i = 0; i < size; i++) {
    variance += pow(values[i] - mean, 2);
  }
  
  return variance / size;
}

void advancedFallDetection() {
  static float prevAccelValues[3][5] = {0}; // Store last 5 values for x,y,z
  static int sampleIndex = 0;
  static bool highAccelDetected = false;
  static unsigned long highAccelTime = 0;
  static bool inactivityDetected = false;

  sensors_event_t event;
  accel.getEvent(&event);

  float accelMag = calculateAccelMagnitude(event.acceleration.x, event.acceleration.y, event.acceleration.z);

  prevAccelValues[0][sampleIndex] = event.acceleration.x;
  prevAccelValues[1][sampleIndex] = event.acceleration.y;
  prevAccelValues[2][sampleIndex] = event.acceleration.z;
  sampleIndex = (sampleIndex + 1) % 5;

  float xVar = calculateVariance(prevAccelValues[0], 5);
  float yVar = calculateVariance(prevAccelValues[1], 5);
  float zVar = calculateVariance(prevAccelValues[2], 5);
  float totalVar = xVar + yVar + zVar;

  // Phase 1: Detect impact (threshold increased)
  if (accelMag > 5.5 && !highAccelDetected) {
    highAccelDetected = true;
    highAccelTime = millis();
  }

  // Phase 2: Inactivity after impact (threshold tightened)
  if (highAccelDetected && !inactivityDetected && millis() - highAccelTime > 300) {
    if (totalVar < 0.1) {
      inactivityDetected = true;
    }

    if (millis() - highAccelTime > 1000) {
      highAccelDetected = false;
    }
  }

  // Phase 3: Confirm fall
  if (inactivityDetected && millis() - highAccelTime > 1000) {
    bool lyingPosition = (abs(abs(event.acceleration.z) - 9.8) < 2.5 && 
                          abs(event.acceleration.x) < 2.5 && 
                          abs(event.acceleration.y) < 2.5);

    if (lyingPosition && !fallDetected) {
      fallDetected = true;
      lastFallTime = millis();

      String location = getLocationString();
      String message = "🚨 Advanced Fall Detection!\nAccel: " + String(accelMag, 1) +
                      "g\nConfidence: High\n" + location;

      sendTwilioSMS(message);
    }

    highAccelDetected = false;
    inactivityDetected = false;
  }
}


void checkResetButton() {
  static unsigned long lastDebounceTime = 0;
  static int lastButtonState = HIGH;
  const unsigned long debounceDelay = 50;
  
  int reading = digitalRead(RESET_BUTTON_PIN);
  
  if (reading != lastButtonState) {
    lastDebounceTime = millis();
  }
  
  if ((millis() - lastDebounceTime) > debounceDelay) {
    if (reading == LOW) { // Button is pressed (assuming active LOW)
      if (fallDetected) {
        fallDetected = false;
        Serial.println("Fall detection reset by physical button");
      }
    }
  }
  
  lastButtonState = reading;
}

void resetFallDetection() {
  fallDetected = false;
  Serial.println("Fall detection reset via web interface");
  server.send(200, "text/plain", "Reset successful");
}

void ADXL345html() {
  sensors_event_t event;
  accel.getEvent(&event);

  calculateAngles(event.acceleration.x, event.acceleration.y, event.acceleration.z);
  String status = fallDetected ? "Fall Detected" : "Normal";

  String data = "[" + String(roll, 2) + "," + 
                     String(pitch, 2) + "," + 
                     String(yaw, 2) + ",\"" + 
                     status + "\"]";

  server.send(200, "application/json", data);
}

// New function to send GPS data
void GPShtml() {
  float latitude = 0.0;
  float longitude = 0.0;
  float speed = 0.0;
  
  if (gps.location.isValid()) {
    latitude = gps.location.lat();
    longitude = gps.location.lng();
  }
  
  if (gps.speed.isValid()) {
    speed = gps.speed.kmph(); // Get speed in km/h
  }
  
  String data = "[" + String(latitude, 6) + "," + 
                     String(longitude, 6) + "," + 
                     String(speed, 1) + "]";
                     
  server.send(200, "application/json", data);
}

void handleRoot() {
  // Updated HTML page with map and reset button will be defined in the html.h file
  server.send(200, "text/html", html_page);
}

void setup() {
  Serial.begin(9600);
  gpsSerial.begin(9600); // GPS module baud rate
  Wire.begin();
  
  // Setup reset button pin
  pinMode(RESET_BUTTON_PIN, INPUT_PULLUP);
  
  if (!accel.begin()) {
    Serial.println("❌ ADXL345 not found");
    while (true);
  }
  accel.setRange(ADXL345_RANGE_16_G);

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ WiFi Connected");
  Serial.println("IP: " + WiFi.localIP().toString());

  // Setup server routes
  server.on("/", handleRoot);
  server.on("/readADXL345", ADXL345html);
  server.on("/readGPS", GPShtml);
  server.on("/resetFall", resetFallDetection); // New endpoint to reset fall detection
  
  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();      // Handle web server requests
  checkResetButton();         // Check if reset button is pressed
  
  while (gpsSerial.available() > 0) {
    gps.encode(gpsSerial.read()); // Continuously decode GPS data
  }
  
  advancedFallDetection();    // Call the advanced fall detection logic
}
