#include <ESP_8_BIT_GFX.h>

// true = NTSC, false = PAL
ESP_8_BIT_GFX video(true, 8);

void setup() {
  video.begin();
}

void loop() {
  video.waitForFrame();
  video.fillScreen(0x00);

  const uint8_t colores[] = {
    0xFF, 0xFC, 0x1F, 0x1C,
    0xE3, 0xE0, 0x03
  };

  for (int i = 0; i < 7; i++) {
    video.fillRect(i * 36, 20, 36, 130, colores[i]);
  }

  video.setTextColor(0xFF);
  video.setTextSize(2);
  video.setCursor(40, 175);
  video.print("HOLA ESP32");
}