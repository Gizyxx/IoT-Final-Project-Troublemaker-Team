#include "animasi_logo.h"

void tampilIntroVideo() {
  oled.clearDisplay();
  oled.display();

  const int frameDelay = 60;

  for (int i = 0; i < animasiLogoallArray_LEN; i++) {
    oled.clearDisplay();
    const unsigned char* bitmap = (const unsigned char*)pgm_read_ptr(&animasiLogoallArray[i]);
    oled.drawBitmap(0, 0, bitmap, SCREEN_WIDTH, SCREEN_HEIGHT, SSD1306_WHITE);
    oled.display();
    delay(frameDelay);
  }

  delay(800);
}

void tampilIntroKeren() {
  oled.clearDisplay();
  oled.display();
  delay(150);

  for (int i = 0; i < 15; i++) {
    int x = random(0, SCREEN_WIDTH);
    int y = random(0, SCREEN_HEIGHT / 2);
    int w = random(10, 40);
    int h = random(2, 10);
    oled.fillRect(x, y, w, h, SSD1306_WHITE);
    oled.display();
    delay(20);
    oled.fillRect(x, y, w, h, SSD1306_BLACK);
  }
  oled.clearDisplay();

  oled.setTextSize(2);
  oled.setTextColor(SSD1306_WHITE);

  oled.setCursor(20, 25);
  oled.print("GIZZY");
  oled.display();
  delay(550);

  oled.setCursor(80, 25);
  oled.print("XX");
  oled.display();
  delay(1200);
}
