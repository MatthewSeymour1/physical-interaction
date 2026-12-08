#define BLYNK_TEMPLATE_ID   "TMPL4Sf_QP176"
#define BLYNK_TEMPLATE_NAME "Security Camera"
#define BLYNK_AUTH_TOKEN    "ukbYzm1ccR76Twx5MPHn2LaaxBD2VoHp"
#define BLYNK_PRINT Serial

#include <WiFi.h>
#include <BlynkSimpleEsp32_SSL.h>

char ssid[] = "ms";
char pass[] = "matthews";

const int LED_PIN = 5;

// V0: switch widget. This code runs whenever the value of V0 changes. 
BLYNK_WRITE(V0) {
  bool blynkButtonValue = param.asInt();
  Blynk.virtualWrite(V1, blynkButtonValue);   // V1: LED widget shows 1 while the sequence runs
  Serial.println(blynkButtonValue ? "Blink button enabled" : "Blink button disabled");
  digitalWrite(LED_PIN, blynkButtonValue);
}

BLYNK_CONNECTED() {
  Blynk.syncVirtual(V0);   // restore the switch state (and so V1) after a reconnection
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
}

void loop() {
  Blynk.run();
}

