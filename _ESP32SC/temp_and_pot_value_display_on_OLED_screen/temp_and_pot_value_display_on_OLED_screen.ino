#include <Arduino.h>
#include <U8x8lib.h>
#include <Wire.h>
//Note: The pins A4 and A5 cannot be used as they are used for IIC comms with the display
//demo of a Grove Sensor on A0 and A7
 
int potPin = 7;   // select the input pin for the potentiometer
int tempPin = 0;
int potValue = 0;  // variable to store the value coming from the pot
int tempValue = 0; //variable to store the value coming from the sensor
 
U8X8_SSD1306_128X64_NONAME_HW_I2C u8x8(/* reset=*/ U8X8_PIN_NONE, /* clock=*/ SCL, /* data=*/ SDA );   // OLEDs without Reset of the Display
 
void setup(void) {
  Serial.begin(115200);
  //pinMode(potPin, INPUT);
  //pinMode(tempPin, INPUT);
  u8x8.begin();
  u8x8.setFlipMode(1);   // Enable (1) and disbale (0) 180 degree rotation of the display content
}
 
void loop(void) {
    u8x8.setFont(u8x8_font_chroma48medium8_r);
    u8x8.setCursor(0, 0);
    u8x8.print("Sensor Values:");
   
    // read the value from the sensor:
    potValue = analogRead(potPin);
    tempValue = analogRead(tempPin);
    u8x8.clearLine(1);
    u8x8.setCursor(0, 1);
    u8x8.print("Pot: ");
    u8x8.setCursor(7, 1);
    u8x8.print(potValue);
 
    u8x8.clearLine(2);
    u8x8.setCursor(0, 2);
    u8x8.print("Temp: ");
    u8x8.setCursor(7, 2);
    u8x8.print(tempValue);
   
    Serial.print("Pot: ");
    Serial.print(potValue);
    Serial.print(", ");
    Serial.print("Temp: ");
    Serial.println(tempValue);
    delay(250);
}






