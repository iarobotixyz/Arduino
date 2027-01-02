#include <ESP_8_BIT_GFX.h>

ESP_8_BIT_GFX video(true, 8); // NTSC

#define IZQUIERDA 32
#define DERECHA   33

// true = juega solo
// false = control con botones
const bool AUTO = true;

const int W = 256;
const int H = 240;
const int PY = 220;
const int PW = 46;
const int R = 3;

const int COLS = 8;
const int FILAS = 5;

bool bloques[FILAS][COLS];

const uint8_t colores[FILAS] = {
  0xE0, // Rojo
  0xFC, // Amarillo
  0x1C, // Verde
  0x1F, // Cian
  0xE3  // Magenta
};

int barra = 105;
int bx, by;
int vx, vy;

int puntos = 0;
int vidas = 3;
int nivel = 1;
int espera = 45;
int restantes = 0;

uint32_t cuadro = 0;

void crearBloques() {
  restantes = FILAS * COLS;

  for (int f = 0; f < FILAS; f++) {
    for (int c = 0; c < COLS; c++) {
      bloques[f][c] = true;
    }
  }
}

void prepararBola() {
  bx = barra + PW / 2;
  by = PY - R - 2;
  vx = 2;
  vy = -3;
  espera = 45;
}

void nuevaPartida() {
  puntos = 0;
  vidas = 3;
  nivel = 1;
  barra = 105;
  crearBloques();
  prepararBola();
}

void setup() {
  pinMode(IZQUIERDA, INPUT_PULLUP);
  pinMode(DERECHA, INPUT_PULLUP);

  video.begin();
  video.setTextSize(1);
  video.setTextWrap(false);

  nuevaPartida();
}

void moverJuego() {
  // Control de la barra
  if (AUTO) {
    int objetivo = bx - PW / 2;

    if (objetivo > barra) barra += 3;
    if (objetivo < barra) barra -= 3;
  } else {
    if (digitalRead(IZQUIERDA) == LOW) barra -= 4;
    if (digitalRead(DERECHA) == LOW) barra += 4;
  }

  barra = constrain(barra, 0, W - PW);

  if (espera > 0) {
    bx = barra + PW / 2;
    by = PY - R - 2;
    espera--;
    return;
  }

  int anteriorY = by;

  bx += vx;
  by += vy;

  // Rebote en paredes
  if (bx <= R) {
    bx = R;
    vx = abs(vx);
  }

  if (bx >= W - R - 1) {
    bx = W - R - 1;
    vx = -abs(vx);
  }

  // Techo
  if (by <= 22 + R) {
    by = 22 + R;
    vy = abs(vy);
  }

  // Rebote en la barra
  if (vy > 0 &&
      anteriorY + R <= PY &&
      by + R >= PY &&
      bx + R >= barra &&
      bx - R <= barra + PW) {

    by = PY - R - 1;
    vy = -abs(vy);

    int impacto = bx - (barra + PW / 2);

    if (impacto < -8) vx = -3;
    else if (impacto > 8) vx = 3;
    else vx = (vx < 0) ? -1 : 1;
  }

  // Colisiones con bloques
  for (int f = 0; f < FILAS; f++) {
    for (int c = 0; c < COLS; c++) {
      if (!bloques[f][c]) continue;

      int xx = 5 + c * 31;
      int yy = 35 + f * 14;

      if (bx + R >= xx &&
          bx - R < xx + 28 &&
          by + R >= yy &&
          by - R < yy + 11) {

        bloques[f][c] = false;
        restantes--;
        puntos += 10;
        vy = -vy;

        if (restantes == 0) {
          nivel++;
          puntos += 100;
          crearBloques();
          prepararBola();
        }

        return;
      }
    }
  }

  // Bola perdida
  if (by > H + R) {
    vidas--;

    if (vidas <= 0) {
      nuevaPartida();
    } else {
      prepararBola();
    }
  }
}

void dibujarJuego() {
  video.fillScreen(0x00);

  // Fondo con estrellas animadas
  for (int i = 0; i < 55; i++) {
    int sx = (i * 67 + 13) % W;
    int sy = (i * 43 + cuadro / 3) % H;

    video.drawPixel(sx, sy,
                    (i % 3 == 0) ? 0x6A : 0x49);
  }

  // Cabecera
  video.fillRect(0, 0, W, 20, 0x02);

  video.setTextColor(0x1F);
  video.setCursor(4, 3);
  video.print("PTS:");
  video.print(puntos);

  video.setTextColor(0xFC);
  video.setCursor(91, 3);
  video.print("NIV:");
  video.print(nivel);

  video.setTextColor(0xE3);
  video.setCursor(167, 3);
  video.print("VIDAS:");
  video.print(vidas);

  video.setTextColor(0xFF);
  video.setCursor(4, 11);
  video.print("ROBOTXYZ ARCADE");

  video.drawFastHLine(0, 20, W, 0x1F);

  // Bloques con brillo
  for (int f = 0; f < FILAS; f++) {
    for (int c = 0; c < COLS; c++) {
      if (!bloques[f][c]) continue;

      int xx = 5 + c * 31;
      int yy = 35 + f * 14;

      video.fillRect(xx, yy, 28, 11, colores[f]);

      video.drawFastHLine(
        xx + 2, yy + 1, 24, 0xFF
      );

      video.drawFastHLine(
        xx + 1, yy + 9, 26, 0x49
      );
    }
  }

  // Barra de neon
  video.fillRoundRect(
    barra, PY, PW, 8, 3, 0x1F
  );

  video.drawFastHLine(
    barra + 5, PY + 1, PW - 10, 0xFF
  );

  // Bola con estela
  video.fillCircle(
    bx - vx, by - vy, 2, 0x83
  );

  video.fillCircle(
    bx, by, R, 0xFF
  );

  if (espera > 0) {
    video.setTextColor(0xFC);
    video.setCursor(85, 145);
    video.print("PREPARATE!");
  }
}

void loop() {
  video.waitForFrame();

  cuadro++;

  // Actualizar cada dos cuadros
  if (cuadro % 2 == 0) {
    moverJuego();
    dibujarJuego();
  }
}