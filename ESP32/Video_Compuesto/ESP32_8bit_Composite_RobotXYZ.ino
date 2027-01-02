#include <ESP_8_BIT_GFX.h>

ESP_8_BIT_GFX video(true, 8); // NTSC, color RGB332

// Colores oscuros para el fondo
const uint8_t fondo[] = {
  0x02, 0x22, 0x42, 0x82,
  0x80, 0x60, 0x40, 0x10
};

// Colores brillantes
const uint8_t neon[] = {
  0x03, 0x83, 0xE3, 0xE0,
  0xFC, 0x1C, 0x1F, 0xFF
};

int x = 45, y = 45;
int dx = 2, dy = 2;
uint32_t frame = 0;

void setup() {
  video.begin();
  video.setTextSize(3);
  video.setTextWrap(false);
}

void loop() {
  video.waitForFrame();

  // 1. Fondo animado de colores
  for (int fila = 0; fila < 240; fila += 8) {
    int c = ((frame / 8) + fila / 24) % 8;
    video.fillRect(0, fila, 256, 8, fondo[c]);
  }

  // 2. Estrellas en movimiento
  for (int i = 0; i < 55; i++) {
    int sx = (i * 73 + 17) % 256;
    int sy = (i * 37 + frame * (1 + i % 3)) % 110;

    video.drawPixel(sx, sy, 0xFF);

    if (i % 5 == 0 && sx < 254) {
      video.drawFastHLine(sx, sy, 3, 0xFF);
    }
  }

  // 3. Suelo estilo arcade en perspectiva
  int horizonte = 115;
  uint8_t grid = neon[(frame / 12 + 3) % 8];

  video.drawFastHLine(0, horizonte, 256, grid);

  for (int i = -8; i <= 8; i++) {
    video.drawLine(
      128 + i * 3, horizonte,
      128 + i * 22, 239,
      grid
    );
  }

  // Líneas horizontales que avanzan hacia la pantalla
  for (int i = 0; i < 9; i++) {
    int t = (i * 10 + frame % 10);
    int gy = horizonte + (t * t * 124) / 9801;

    if (gy < 240) {
      video.drawFastHLine(0, gy, 256, grid);
    }
  }

  // 4. Nombre robotxyz con efecto neón
  uint8_t color = neon[(frame / 5) % 8];

  video.fillRoundRect(x - 4, y - 4, 152, 32, 5, 0x00);
  video.drawRoundRect(x - 4, y - 4, 152, 32, 5, color);

  // Sombra
  video.setTextSize(3);
  video.setTextColor(0xE3);
  video.setCursor(x + 2, y + 2);
  video.print("robotxyz");

  // Texto principal
  video.setTextColor(color);
  video.setCursor(x, y);
  video.print("robotxyz");

  // 5. Movimiento con rebote
  x += dx;
  y += dy;

  if (x >= 104) { x = 104; dx = -2; }
  if (x <= 8)   { x = 8;   dx = 2; }

  if (y >= 210) { y = 210; dy = -2; }
  if (y <= 10)  { y = 10;  dy = 2; }

  frame++;
}