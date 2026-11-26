#include <Arduino.h>
#include <U8x8lib.h>
#include <Wire.h>

bool is1 = true;
const int LDR_PIN = A0;

U8X8_SSD1306_128X64_NONAME_HW_I2C u8x8(/* reset=*/ U8X8_PIN_NONE, /* clock=*/ SCL, /* data=*/ SDA );   // OLEDs without Reset of the Display

void setup(void) {
  u8x8.begin();
  u8x8.setFlipMode(1);   // Enable (1) and disbale (0) 180 degree rotation of the display content
  analogReadResolution(12);
}

void loop(void) {
  int reading = analogRead(LDR_PIN);
  u8x8.setFont(u8x8_font_chroma48medium8_r);
  u8x8.setCursor(0, 1);
  u8x8.print("Light: ");
  u8x8.print(reading);
  u8x8.setCursor(0, 3);
  u8x8.print("Hello World!");

  // Flips the screen rotation upside down every second. 
  // setFlipMode() only accepts 1, or 0, so it can't be at a 45 degree angle for example. 
  // if (is1) {
  //   u8x8.setFlipMode(0);
  //   is1 = false;
  // }
  // else {
  //   u8x8.setFlipMode(1);
  //   is1 = true;
  // }
  // delay(1000);
}