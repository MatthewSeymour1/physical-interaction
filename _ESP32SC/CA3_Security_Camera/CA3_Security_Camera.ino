#define BLYNK_PRINT Serial
#include <secrets.h>
#include <Arduino.h>
#include "esp_camera.h"
#include <WiFi.h>
#include <BlynkSimpleEsp32_SSL.h>
#include <HTTPClient.h>
#include <WiFiClientSecure.h>
#include "board_config.h"
#include <Preferences.h>
#include <U8x8lib.h>
#include <Wire.h>

U8X8_SSD1306_128X64_NONAME_HW_I2C u8x8(/* reset=*/ U8X8_PIN_NONE, /* clock=*/ SCL, /* data=*/ SDA );   // OLEDs without Reset of the Display
Preferences prefs;

// The OLED display uses GPIO pins 5 and 6.
const int CAMERA_BUTTON_VPIN = V0;
const int LED_WIDGET_VPIN = V1;
const int SECURITY_CAMERA_IMAGE_VPIN = V6;
const int MOST_RECENT_IMAGE_VPIN = V7;

const int BUTTON_PIN = 1;
const int LED_PIN = 2;
const int PIR_PIN = 3;
const int BUZZER_PIN = 4;

const unsigned long buttonDebounceDelay = 50;
const unsigned long uploadCooldown = 2000;
unsigned long lastConnectToBlynkAttempt = 0;
unsigned long lastButtonChange = 0;
unsigned long lastPhotoUploaded = 0;
int lastButtonReading = HIGH;
int buttonValue = HIGH;
int galleryIndexToReplace = 0;
int successiveFailedCaptures = 0;
const int galleryLength = 20;
bool cameraReady = false;

void setup() {
  Serial.begin(115200);
  Serial.setDebugOutput(true);
  Serial.println();
  prefs.begin("camera", false);
  galleryIndexToReplace = prefs.getInt("galleryIndex", 0); // Checks the permanent memory for the value of galleryIndex, and if it isn't there, it defaults to 0. 

  // Starts the OLED screen. 
  u8x8.begin();
  u8x8.setFlipMode(1); // Enable (1) and disbale (0) 180 degree rotation of the display content
  u8x8.setFont(u8x8_font_chroma48medium8_r);

  pinMode(LED_PIN, OUTPUT);
  pinMode(PIR_PIN, INPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  cameraReady = setupCamera();

  connectWifi();

  Blynk.config(BLYNK_AUTH_TOKEN);
  Blynk.connect();
  if (cameraReady) {
    displayOledMessage("Camera Ready!", "");
  }
  else {
    displayOledMessage("Camera Error", "");
  }
}

void loop() {
  if (!cameraReady) {
    displayOledMessage("Camera Error", "");
    delay(5000);
    cameraReady = setupCamera();
    if (cameraReady) {
      displayOledMessage("Camera Ready!", "");
    }
    return;
  }
  if (WiFi.status() != WL_CONNECTED) {
    connectWifi();
    displayOledMessage("Camera Ready!", "");
    return;
  }
  if (Blynk.connected()) {
    Blynk.run();
  }
  else if (millis() - lastConnectToBlynkAttempt > 30000) { // If tries to connect to Blynk every 30 seconds. 
    lastConnectToBlynkAttempt = millis();
    Blynk.connect(5000); // times out after 5 seconds of trying to connect. 
  }

  int pirValue = digitalRead(PIR_PIN);

  // Debounced button handling
  int buttonReading = digitalRead(BUTTON_PIN);
  if (buttonReading != lastButtonReading) {
    lastButtonChange = millis();
    lastButtonReading = buttonReading;
  }
  if (millis() - lastButtonChange > buttonDebounceDelay && buttonReading != buttonValue) {
    buttonValue = buttonReading;
    if (buttonValue == LOW && millis() - lastPhotoUploaded > uploadCooldown) {   // pressed (INPUT_PULLUP reads LOW)
      takePhoto();
      Blynk.logEvent("movement_detected_uploaded_photo");
    }
  }
  else if (pirValue && millis() - lastPhotoUploaded > uploadCooldown) {
    displayOledMessage("Movement", "Detected!");
    takePhoto();
    Blynk.logEvent("movement_detected_uploaded_photo"); // Sends notification to user's phone. 
  }
}

void displayOledMessage(String topLine, String bottomLine) {
  u8x8.clear();
  u8x8.setCursor((16 - topLine.length()) / 2, 3); // Automatically centers the text. 
  u8x8.print(topLine);
  u8x8.setCursor((16 - bottomLine.length()) / 2, 4);
  u8x8.print(bottomLine);
}

bool setupCamera() {
  // Pin mapping
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  // Image settings
  config.xclk_freq_hz = 20000000;
  config.frame_size = FRAMESIZE_UXGA;
  config.pixel_format = PIXFORMAT_JPEG;
  config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
  config.fb_location = CAMERA_FB_IN_PSRAM;
  config.jpeg_quality = 12;
  config.fb_count = 1;

  // Checks if PSRAM is enabled. 
  // With PSRAM, use higher JPEG quality and two frame buffers
  if (psramFound()) {
    config.jpeg_quality = 10;
    config.fb_count = 2;
    config.grab_mode = CAMERA_GRAB_LATEST;
  } else {
    Serial.println("PSRAM not found: set Tools, PSRAM, OPI PSRAM");
    config.frame_size = FRAMESIZE_SVGA;
    config.fb_location = CAMERA_FB_IN_DRAM;
  }

  // Tries to start the camera
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x\n", err);
    return false;
  }

  // creates a variable that points to the camera so that the camera's settings can be changed. 
  sensor_t *s = esp_camera_sensor_get();
  if (s) { // Checks that the camera exists. 
    Serial.printf("Sensor PID: 0x%x\n", s->id.PID);
    // The OV3660 starts flipped vertically and slightly oversaturated
    if (s->id.PID == OV3660_PID) {
      s->set_vflip(s, 1);
      s->set_brightness(s, 1);
      s->set_saturation(s, -2);
    }
    s->set_framesize(s, FRAMESIZE_QVGA); // Smaller frame size while idle, to reduce heat. 
  }
  return true;
}

void connectWifi() {
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  WiFi.setSleep(false);

  Serial.print("WiFi connecting");
  String connectingArray[] = {"connecting   ", "connecting.  ", "connecting.. ", "connecting..."};
  int connectingArrayIndex = 0;

  while (WiFi.status() != WL_CONNECTED) {
    displayOledMessage("WiFi", connectingArray[connectingArrayIndex]);
    Serial.print(".");
    if (connectingArrayIndex >= 3) {
      connectingArrayIndex = 0;
    }
    else {
      connectingArrayIndex = connectingArrayIndex + 1;
    }
    delay(300);
  }
  displayOledMessage("WiFi", "Connected!");
}

// This code runs when the button on the Blynk dashboard is pressed. 
BLYNK_WRITE(V0) { // V0 is CAMERA_BUTTON_VPIN
  bool blynkButtonValue = param.asInt();
  if (blynkButtonValue && millis() - lastPhotoUploaded > uploadCooldown) {
    takePhoto();
  }
  else {
    Blynk.virtualWrite(CAMERA_BUTTON_VPIN, false);
  }
}

// This code runs upon connecting to Blynk, it resets the Blynk dashboard values as well as the LED. 
BLYNK_CONNECTED() {
  digitalWrite(LED_PIN, LOW);
  Blynk.virtualWrite(LED_WIDGET_VPIN, false);
  Blynk.virtualWrite(CAMERA_BUTTON_VPIN, false);
  Blynk.setProperty(CAMERA_BUTTON_VPIN, "isDisabled", false);
}

// Switches to a larger size, captures, uploads, then switches back to the smaller frame size. 
void takePhoto() {
  if (!cameraReady) {
    Serial.println("Camera not ready");
    return;
  }
  sensor_t *s = esp_camera_sensor_get();
  if (!s) {
    Serial.println("No sensor object");
    return;
  }

  // Toggle the dashboard widgets, LED, and buzzer. 
  digitalWrite(LED_PIN, HIGH);
  Blynk.virtualWrite(LED_WIDGET_VPIN, true);
  Blynk.virtualWrite(CAMERA_BUTTON_VPIN, true);
  Blynk.setProperty(CAMERA_BUTTON_VPIN, "isDisabled", true);
  tone(BUZZER_PIN, 500);

  s->set_framesize(s, psramFound() ? FRAMESIZE_UXGA : FRAMESIZE_SVGA);
  delay(200);

  noTone(BUZZER_PIN);

  // Discard stale frames left over from the old resolution
  for (int i = 0; i < 2; i++) {
    camera_fb_t *old = esp_camera_fb_get();
    if (old) esp_camera_fb_return(old);
  }

  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) {
    successiveFailedCaptures = successiveFailedCaptures + 1;
    if (successiveFailedCaptures >= 5) {
      cameraReady = false;
    }
    Serial.println("Capture failed");
    displayOledMessage("Capture", "failed");
  } else {
    successiveFailedCaptures = 0;
    Serial.printf("Captured %ux%u, %u bytes\n", fb->width, fb->height, (unsigned)fb->len);
    displayOledMessage("Uploading", "Photo...");
    uploadFrame(fb); // Upload the photo. 
    esp_camera_fb_return(fb); // Always return the buffer. 
  }

  s->set_framesize(s, FRAMESIZE_QVGA);

  // Toggle the dashboard widgets and the LED.
  digitalWrite(LED_PIN, LOW);
  Blynk.virtualWrite(LED_WIDGET_VPIN, false);
  Blynk.virtualWrite(CAMERA_BUTTON_VPIN, false);
  Blynk.setProperty(CAMERA_BUTTON_VPIN, "isDisabled", false);

  delay(1000); // Gives time for the user to read the OLED message that shows if the photo was uploaded successfully or not before it is overwritten. 
  lastPhotoUploaded = millis();
  displayOledMessage("Camera Ready!", "");
}

// Sends one JPEG frame to the server. Returns true on HTTP 200.
bool uploadFrame(camera_fb_t *fb) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WiFi not connected");
    return false;
  }

  Serial.printf("Free heap: %u bytes, free PSRAM: %u bytes\n",
                (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getFreePsram());

  WiFiClientSecure client;
  client.setInsecure();   // no certificate check, for learning only

  HTTPClient http;
  http.begin(client, UPLOAD_URL);
  http.setTimeout(20000);
  http.addHeader("Content-Type", "image/jpeg");
  http.addHeader("X-Api-Key", API_KEY);

  int code = http.POST(fb->buf, fb->len);
  Serial.printf("Upload response: %d\n", code);
  if (code == 200) {
    String uploadedImageURL = http.getString();
    Serial.println(uploadedImageURL);
    Blynk.setProperty(SECURITY_CAMERA_IMAGE_VPIN, "url", galleryIndexToReplace, uploadedImageURL);
    Blynk.setProperty(MOST_RECENT_IMAGE_VPIN, "url", 0, uploadedImageURL);
    if (galleryIndexToReplace >= galleryLength - 1) {
      galleryIndexToReplace = 0;
    }
    else {
      galleryIndexToReplace = galleryIndexToReplace + 1;
    }
    prefs.putInt("galleryIndex", galleryIndexToReplace);

    displayOledMessage("Photo", "Uploaded!");
  }
  else {
    displayOledMessage("Upload", "Failed");
  }
  http.end();
  return code == 200;
}









