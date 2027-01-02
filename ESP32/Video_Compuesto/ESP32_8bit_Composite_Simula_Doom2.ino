#include <ESP_8_BIT_GFX.h>
#include <math.h>

ESP_8_BIT_GFX video(true, 8); // NTSC

// true = recorrido automatico
// false = control con joystick
const bool DEMO = true;

#define JOY_X 34
#define JOY_Y 35

const int MW = 12;
const int MH = 12;

const char mapa[MH][MW + 1] = {
  "############",
  "#..........#",
  "#.##..###..#",
  "#.#......#.#",
  "#.#.####.#.#",
  "#....#.....#",
  "#.##.#.##..#",
  "#....#.....#",
  "#.###..###.#",
  "#..........#",
  "#..........#",
  "############"
};

float px = 1.5f;
float py = 1.5f;
float angulo = 0.0f;

uint32_t cuadro = 0;

// Ruta automatica
const float rutaX[] = {
  10.5f, 10.5f, 1.5f, 1.5f
};

const float rutaY[] = {
  1.5f, 10.5f, 10.5f, 1.5f
};

int destino = 0;

// Colores RGB332
const uint8_t NEGRO = 0x00;
const uint8_t BLANCO = 0xFF;
const uint8_t ROJO = 0xE0;
const uint8_t AMARILLO = 0xFC;

// Reducir luminosidad de un color
uint8_t oscurecer(uint8_t color, int nivel) {
  nivel = constrain(nivel, 1, 4);

  int r = ((color >> 5) & 7) * nivel / 4;
  int g = ((color >> 2) & 7) * nivel / 4;
  int b = (color & 3) * nivel / 4;

  return (r << 5) | (g << 2) | b;
}

// Comprobar paredes
bool libre(float x, float y) {
  const float margen = 0.18f;

  for (int a = -1; a <= 1; a += 2) {
    for (int b = -1; b <= 1; b += 2) {
      int mx = (int)floorf(x + a * margen);
      int my = (int)floorf(y + b * margen);

      if (mx < 0 || mx >= MW ||
          my < 0 || my >= MH) {
        return false;
      }

      if (mapa[my][mx] == '#') {
        return false;
      }
    }
  }

  return true;
}

void avanzar(float velocidad) {
  float nx = px + cosf(angulo) * velocidad;
  float ny = py + sinf(angulo) * velocidad;

  if (libre(nx, py)) px = nx;
  if (libre(px, ny)) py = ny;
}

void moverJugador() {
  if (DEMO) {
    float dx = rutaX[destino] - px;
    float dy = rutaY[destino] - py;

    float distancia = sqrtf(dx * dx + dy * dy);

    if (distancia < 0.22f) {
      destino = (destino + 1) % 4;
      return;
    }

    float objetivo = atan2f(dy, dx);
    float giro = objetivo - angulo;

    // Normalizar angulo
    while (giro > 3.14159f) giro -= 6.28318f;
    while (giro < -3.14159f) giro += 6.28318f;

    angulo += constrain(giro, -0.12f, 0.12f);

    if (fabsf(giro) < 0.16f) {
      avanzar(0.07f);
    }

  } else {
    int jx = analogRead(JOY_X);
    int jy = analogRead(JOY_Y);

    if (jx < 1300) angulo -= 0.09f;
    if (jx > 2800) angulo += 0.09f;

    if (jy < 1300) avanzar(0.07f);
    if (jy > 2800) avanzar(-0.06f);
  }
}

// Techo y suelo
void dibujarEscenario() {
  video.fillScreen(NEGRO);

  // Techo oscuro
  for (int y = 24; y < 112; y += 8) {
    uint8_t c = (y < 64) ? 0x24 : 0x49;
    video.fillRect(0, y, 256, 8, c);
  }

  // Suelo de piedra
  for (int y = 112; y < 220; y += 6) {
    uint8_t c = (y > 165) ? 0x49 : 0x24;
    video.fillRect(0, y, 256, 6, c);
  }

  // Lineas de perspectiva del suelo
  for (int x = -256; x <= 512; x += 32) {
    video.drawLine(
      128, 112,
      x, 219,
      0x49
    );
  }

  for (int i = 1; i <= 7; i++) {
    int y = 112 + (i * i * 106) / 49;
    video.drawFastHLine(0, y, 256, 0x24);
  }
}

// Raycasting 3D
void render3D() {
  float dirX = cosf(angulo);
  float dirY = sinf(angulo);

  float planoX = -dirY * 0.66f;
  float planoY = dirX * 0.66f;

  // Cada rayo dibuja 4 columnas de pixeles
  for (int x = 0; x < 256; x += 4) {
    float camX = 2.0f * x / 256.0f - 1.0f;

    float rayX = dirX + planoX * camX;
    float rayY = dirY + planoY * camX;

    int mx = (int)px;
    int my = (int)py;

    float deltaX = fabsf(rayX) < 0.00001f
                   ? 1e20f : fabsf(1.0f / rayX);

    float deltaY = fabsf(rayY) < 0.00001f
                   ? 1e20f : fabsf(1.0f / rayY);

    int pasoX, pasoY;
    float ladoX, ladoY;

    if (rayX < 0) {
      pasoX = -1;
      ladoX = (px - mx) * deltaX;
    } else {
      pasoX = 1;
      ladoX = (mx + 1.0f - px) * deltaX;
    }

    if (rayY < 0) {
      pasoY = -1;
      ladoY = (py - my) * deltaY;
    } else {
      pasoY = 1;
      ladoY = (my + 1.0f - py) * deltaY;
    }

    int lado = 0;

    // Buscar interseccion con pared
    for (int paso = 0; paso < 32; paso++) {
      if (ladoX < ladoY) {
        ladoX += deltaX;
        mx += pasoX;
        lado = 0;
      } else {
        ladoY += deltaY;
        my += pasoY;
        lado = 1;
      }

      if (mx < 0 || mx >= MW ||
          my < 0 || my >= MH) {
        break;
      }

      if (mapa[my][mx] == '#') break;
    }

    float dist;

    if (lado == 0) {
      dist = ladoX - deltaX;
    } else {
      dist = ladoY - deltaY;
    }

    if (dist < 0.1f) dist = 0.1f;

    float impacto = lado == 0
      ? py + dist * rayY
      : px + dist * rayX;

    impacto -= floorf(impacto);

    int texX = (int)(impacto * 64);

    int altura = (int)(155.0f / dist);
    altura = constrain(altura, 1, 1600);

    int arriba = 112 - altura / 2;
    int abajo = arriba + altura;

    int inicio = max(24, arriba);
    int fin = min(220, abajo);

    // Ladrillos rojos y metalicos
    uint8_t base;

    if ((mx + my) % 3 == 0)
      base = 0xE4;
    else if ((mx + my) % 3 == 1)
      base = 0xA8;
    else
      base = 0x92;

    int luz = 4;

    if (dist > 2.5f) luz = 3;
    if (dist > 5.0f) luz = 2;
    if (dist > 8.0f) luz = 1;

    if (lado == 1 && luz > 1) luz--;

    // Textura de ladrillos
    for (int y = inicio; y < fin; y += 6) {
      int texY = ((y - arriba) * 64) / altura;

      int fila = texY / 16;
      int desplazado = texX + ((fila & 1) * 16);

      bool junta =
        (texY % 16 < 2) ||
        (desplazado % 32 < 2);

      uint8_t color = junta
        ? 0x24
        : oscurecer(base, luz);

      video.fillRect(
        x, y, 4,
        min(6, fin - y),
        color
      );
    }
  }
}

// Minimapita
void dibujarMapa() {
  const int tam = 3;
  const int ox = 210;
  const int oy = 30;

  video.fillRect(207, 27, 42, 42, NEGRO);

  for (int y = 0; y < MH; y++) {
    for (int x = 0; x < MW; x++) {
      if (mapa[y][x] == '#') {
        video.fillRect(
          ox + x * tam,
          oy + y * tam,
          tam - 1,
          tam - 1,
          0xA8
        );
      }
    }
  }

  video.fillCircle(
    ox + (int)(px * tam),
    oy + (int)(py * tam),
    2,
    AMARILLO
  );
}

// Interfaz estilo retro
void dibujarHUD() {
  video.fillRect(0, 0, 256, 24, NEGRO);

  video.setTextSize(2);
  video.setTextColor(ROJO);
  video.setCursor(6, 4);
  video.print("HELL MAZE");

  video.setTextSize(1);
  video.setTextColor(AMARILLO);
  video.setCursor(165, 8);
  video.print("LEVEL 01");

  video.drawFastHLine(0, 23, 256, ROJO);

  // Barra inferior
  video.fillRect(0, 220, 256, 20, NEGRO);
  video.drawFastHLine(0, 220, 256, ROJO);

  video.setTextColor(BLANCO);
  video.setCursor(5, 227);
  video.print("ROBOTXYZ");

  video.setTextColor(AMARILLO);
  video.setCursor(90, 227);
  video.print("HEALTH 100");

  video.setTextColor(0x1F);
  video.setCursor(179, 227);
  video.print("3D FPS");
}

// Luces de emergencia
void dibujarLuces() {
  if ((cuadro / 8) % 8 == 0) {
    video.fillRect(0, 24, 12, 3, ROJO);
    video.fillRect(244, 24, 12, 3, ROJO);
  }
}

void setup() {
  video.begin();
  video.setTextWrap(false);
}

void loop() {
  video.waitForFrame();

  cuadro++;

  // Reducir carga del procesador
  if (cuadro % 3 != 0) return;

  moverJugador();

  dibujarEscenario();
  render3D();
  dibujarMapa();
  dibujarLuces();
  dibujarHUD();
}