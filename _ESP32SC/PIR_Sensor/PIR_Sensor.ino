const int LED_PIN = 5;
const int PIR_PIN = 4;
int pirValue = LOW;
unsigned long lastPrint = 0;
const unsigned long printDelay = 500;

void  setup() {
  Serial.begin(9600); 
  pinMode(LED_PIN, OUTPUT);
  pinMode(PIR_PIN, INPUT);
}

void loop(){
    pirValue = digitalRead(PIR_PIN);
    digitalWrite(LED_PIN, pirValue);

  if (millis() - lastPrint > printDelay) {
    if (pirValue == HIGH) {
      Serial.println("MOVEMENT DETECTED");
    }
    else if (pirValue == LOW) {
      Serial.println("no movement detected");
    }
    lastPrint = millis();
  }
}







