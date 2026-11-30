#include "animasi_logo.h"

#define NOTE_E5 659
#define NOTE_D5 587
#define NOTE_FS4 370
#define NOTE_GS4 415
#define NOTE_CS5 554
#define NOTE_B4 494
#define NOTE_A4 440
#define NOTE_GIS4 415

void tampilIntroVideo() {
  oled.clearDisplay();
  oled.display();

  const int frameDelay = 25;

  for (int i = 0; i < animasiLogoallArray_LEN; i++) {
    oled.clearDisplay();
    const unsigned char* bitmap = (const unsigned char*)pgm_read_ptr(&animasiLogoallArray[i]);
    oled.drawBitmap(0, 0, bitmap, SCREEN_WIDTH, SCREEN_HEIGHT, SSD1306_WHITE);
    oled.display();

    if (i < 20) {
      bunyiNada(random(200, 500), 0);
    } else if (i < 60) {
      int pitch = map(i, 20, 60, 500, 1500);
      bunyiNada(pitch, 0);
    } else {
      bunyiMati();
    }

    delay(frameDelay);
  }

  bunyiNada(2000, 0);
  delay(90);
  bunyiNada(2500, 0);
  delay(100);
  bunyiMati();

  delay(800);
}

void tampilIntroKeren() {
  int melody[] = {
    NOTE_E5, NOTE_D5, NOTE_FS4, NOTE_GS4,
    NOTE_CS5, NOTE_B4, NOTE_A4, NOTE_GIS4,
    NOTE_B4, NOTE_A4
  };
  int noteDurations[] = {
    150, 150, 125, 125,
    150, 150, 125, 125,
    150, 400
  };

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

  for (int i = 0; i < 4; i++) {
    bunyiNada(melody[i], 0);
    delay(noteDurations[i]);
    bunyiMati();
    delay(40);
  }

  oled.setCursor(80, 25);
  oled.print("XX");
  oled.display();

  for (int i = 4; i < 10; i++) {
    bunyiNada(melody[i], 0);
    delay(noteDurations[i]);
    bunyiMati();
    delay(40);
  }

  delay(1200);
}
