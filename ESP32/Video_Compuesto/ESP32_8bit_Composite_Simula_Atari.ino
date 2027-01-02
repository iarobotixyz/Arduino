#include <ESP_8_BIT_GFX.h>

ESP_8_BIT_GFX video(true, 8); // NTSC

// true = demo automática
// false = jugar con joystick
const bool DEMO = true;

#define JOY_X 34
#define JOY_Y 35
#define BOTON 32

const int W = 256;
const int H = 240;
const int N = 3;

struct Pato {
  int x, y;
  int vx, vy;
  int espera;
};

Pato patos[N];

int cx = 128;
int cy = 100;

int puntos = 0;
int capturas = 0;

uint32_t cuadro = 0;
uint32_t ultimoBoton = 0;
bool botonAnterior = false;

// Colores RGB332
const uint8_t CIELO = 0x3F;
const uint8_t VERDE = 0x1C;
const uint8_t OSCURO = 0x00;
const uint8_t BLANCO = 0xFF;
const uint8_t NARANJA = 0xF0;
const uint8_t AMARILLO = 0xFC;

void lanzarPato(int i) {
  bool derecha = random(2);

  patos[i].x = derecha ? 20 : 235;
  patos[i].y = random(42, 155);

  int velocidad = random(2, 5);
  patos[i].vx = derecha ? velocidad : -velocidad;
  patos[i].vy = random(2) ? 1 : -1;
  patos[i].espera = 0;
}

void setup() {
  pinMode(BOTON, INPUT_PULLUP);

  video.begin();
  video.setTextSize(1);
  video.setTextWrap(false);

  for (int i = 0; i < N; i++) {
    lanzarPato(i);
  }
}

void nube(int x, int y) {
  video.fillCircle(x, y, 7, BLANCO);
  video.fillCircle(x + 9, y - 4, 9, BLANCO);
  video.fillCircle(x + 20, y, 7, BLANCO);
  video.fillRect(x, y, 21, 7, BLANCO);
}

void dibujarPaisaje() {
  // Cielo con franjas de color
  video.fillScreen(CIELO);

  video.fillRect(0, 25, W, 40, 0x1F);
  video.fillRect(0, 65, W, 45, 0x1B);
  video.fillRect(0, 110, W, 60, 0x3F);

  // Sol
  video.fillCircle(218, 45, 17, AMARILLO);

  // Nubes en movimiento
  int desplazamiento = (cuadro / 4) % 300;

  nube(desplazamiento - 30, 53);
  nube((desplazamiento + 115) % 300 - 30, 82);

  // Montañas lejanas
  video.fillTriangle(0, 190, 54, 133,
                     110, 190, 0x0C);

  video.fillTriangle(75, 190, 151, 140,
                     222, 190, 0x0C);

  video.fillTriangle(155, 190, 225, 145,
                     255, 190, 0x0C);

  // Campo
  video.fillRect(0, 182, W, 58, VERDE);

  video.fillRect(0, 210, W, 30, 0x0C);

  // Hierba
  for (int x = 2; x < W; x += 7) {
    int y = 184 + (x * 13 % 48);

    video.drawLine(x, y, x - 2, y - 4, 0x08);
    video.drawLine(x, y, x + 2, y - 3, 0x1C);
  }
}

void dibujarPato(int i) {
  int x = patos[i].x;
  int y = patos[i].y;

  int dir = patos[i].vx > 0 ? 1 : -1;
  int ala = ((cuadro / 3) % 2 == 0) ? -9 : 8;

  // Cola
  video.fillTriangle(
    x - dir * 10, y,
    x - dir * 16, y - 7,
    x - dir * 13, y + 4,
    OSCURO
  );

  // Cuerpo
  video.fillCircle(x, y, 9, OSCURO);
  video.fillCircle(x - dir * 5, y, 7, 0xA4);
  video.fillCircle(x + dir * 4, y, 7, 0xC8);

  // Ala aleteando
  video.fillTriangle(
    x - dir * 6, y,
    x - dir * 11, y + ala,
    x + dir * 2, y - 2,
    0x6D
  );

  // Cabeza
  video.fillCircle(x + dir * 9, y - 7, 6, 0x10);
  video.fillCircle(x + dir * 9, y - 8, 5, 0x1C);

  // Pico
  video.fillTriangle(
    x + dir * 13, y - 8,
    x + dir * 20, y - 5,
    x + dir * 13, y - 3,
    NARANJA
  );

  // Ojo
  video.fillCircle(
    x + dir * 11, y - 10, 2, BLANCO
  );

  video.drawPixel(x + dir * 12, y - 10, OSCURO);
}

void moverPatos() {
  for (int i = 0; i < N; i++) {
    Pato &p = patos[i];

    if (p.espera > 0) {
      p.espera--;

      if (p.espera == 0) lanzarPato(i);

      continue;
    }

    p.x += p.vx;
    p.y += p.vy;

    if (p.x < 18) {
      p.x = 18;
      p.vx = abs(p.vx);
    }

    if (p.x > 236) {
      p.x = 236;
      p.vx = -abs(p.vx);
    }

    if (p.y < 43) {
      p.y = 43;
      p.vy = 1;
    }

    if (p.y > 165) {
      p.y = 165;
      p.vy = -1;
    }
  }
}

void moverCursor() {
  if (DEMO) {
    // Sigue automáticamente al primer pato disponible
    for (int i = 0; i < N; i++) {
      if (patos[i].espera > 0) continue;

      cx += constrain(patos[i].x - cx, -5, 5);
      cy += constrain(patos[i].y - cy, -4, 4);
      break;
    }

    return;
  }

  int jx = analogRead(JOY_X);
  int jy = analogRead(JOY_Y);

  if (jx < 1300) cx -= 3;
  if (jx > 2800) cx += 3;

  if (jy < 1300) cy -= 3;
  if (jy > 2800) cy += 3;

  cx = constrain(cx, 8, 247);
  cy = constrain(cy, 33, 231);
}

void capturar() {
  for (int i = 0; i < N; i++) {
    if (patos[i].espera > 0) continue;

    int distanciaX = abs(cx - patos[i].x);
    int distanciaY = abs(cy - patos[i].y);

    if (distanciaX < 17 && distanciaY < 15) {
      puntos += 100;
      capturas++;

      patos[i].espera = 45;
      break;
    }
  }
}

void dibujarCursor() {
  uint8_t color = AMARILLO;

  video.drawCircle(cx, cy, 8, OSCURO);
  video.drawCircle(cx, cy, 7, color);

  video.drawFastHLine(cx - 12, cy, 8, color);
  video.drawFastHLine(cx + 5, cy, 8, color);

  video.drawFastVLine(cx, cy - 12, 8, color);
  video.drawFastVLine(cx, cy + 5, 8, color);

  video.drawPixel(cx, cy, BLANCO);
}

void dibujarHUD() {
  video.fillRect(0, 0, W, 25, OSCURO);

  video.setTextColor(AMARILLO);
  video.setCursor(4, 3);
  video.print("ROBOTXYZ ARCADE");

  video.setTextColor(BLANCO);
  video.setCursor(4, 14);
  video.print("PTS:");
  video.print(puntos);

  video.setCursor(145, 14);
  video.print("PATOS:");
  video.print(capturas);

  video.drawFastHLine(0, 24, W, NARANJA);
}

void loop() {
  video.waitForFrame();
  cuadro++;

  // Actualización a unos 30 FPS en NTSC
  if (cuadro % 2 != 0) return;

  moverPatos();
  moverCursor();

  if (DEMO) {
    if (cuadro % 20 == 0) {
      capturar();
    }
  } else {
    bool boton = digitalRead(BOTON) == LOW;

    if (boton && !botonAnterior &&
        millis() - ultimoBoton > 180) {
      capturar();
      ultimoBoton = millis();
    }

    botonAnterior = boton;
  }

  dibujarPaisaje();

  for (int i = 0; i < N; i++) {
    if (patos[i].espera == 0) {
      dibujarPato(i);
    }
  }

  dibujarCursor();
  dibujarHUD();
}