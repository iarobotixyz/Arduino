#include <ESP_8_BIT_GFX.h>
#include <math.h>

ESP_8_BIT_GFX video(true, 8); // NTSC
const bool DEMO = true;     // false = joystick
#define JOY_X 34
#define JOY_Y 35

const int MW = 12, MH = 12;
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

const uint8_t NEGRO = 0x00;
const uint8_t VERDE_OSCURO = 0x08;
const uint8_t VERDE = 0x1C;
const uint8_t VERDE_CLARO = 0x7C;
const uint8_t BRILLO = 0xBF;
const uint8_t BLANCO_VERDE = 0xDF;

float px = 1.5f, py = 1.5f, angulo = 0;
uint32_t cuadro = 0;

// Glifos hexadecimales de 3 x 5 p?xeles.
const uint16_t glifos[16] = {
  0b111101101101111, 0b010110010010111,
  0b111001111100111, 0b111001111001111,
  0b101101111001001, 0b111100111001111,
  0b111100111101111, 0b111001001001001,
  0b111101111101111, 0b111101111001111,
  0b010101111101101, 0b110101110101110,
  0b111100100100111, 0b110101101101110,
  0b111100111100111, 0b111100111100100
};

uint32_t ruido(uint32_t n) {
  n ^= n >> 16;
  n *= 0x7feb352dU;
  n ^= n >> 15;
  n *= 0x846ca68bU;
  return n ^ (n >> 16);
}

bool pixelGlifo(int letra, int x, int y) {
  if (x < 0 || x >= 3 || y < 0 || y >= 5) return false;
  return (glifos[letra & 15] >> (14 - y * 3 - x)) & 1;
}

void dibujarGlifo(int x, int y, int letra, uint8_t color) {
  for (int j = 0; j < 5; j++)
    for (int i = 0; i < 3; i++)
      if (pixelGlifo(letra, i, j))
        video.fillRect(x + i, y + j, 1, 1, color);
}

bool libre(float x, float y) {
  const float m = 0.18f;
  for (int a = -1; a <= 1; a += 2)
    for (int b = -1; b <= 1; b += 2) {
      int cx = (int)floorf(x + a * m);
      int cy = (int)floorf(y + b * m);
      if (cx < 0 || cx >= MW || cy < 0 || cy >= MH ||
          mapa[cy][cx] == '#') return false;
    }
  return true;
}

void avanzar(float v) {
  float nx = px + cosf(angulo) * v;
  float ny = py + sinf(angulo) * v;
  if (libre(nx, py)) px = nx;
  if (libre(px, ny)) py = ny;
}

// Ruta por centros de celdas mediante b?squeda en anchura.
int ruta[MW * MH], largo = 0, indice = 1, sentido = 1;

void crearRuta() {
  int cola[MW * MH], previo[MW * MH];
  for (int i = 0; i < MW * MH; i++) previo[i] = -1;
  int inicio = MW + 1, meta = 10 * MW + 10;
  int cabeza = 0, fin = 0;
  cola[fin++] = inicio;
  previo[inicio] = inicio;
  const int dx[4] = {1, -1, 0, 0};
  const int dy[4] = {0, 0, 1, -1};
  while (cabeza < fin) {
    int actual = cola[cabeza++];
    if (actual == meta) break;
    for (int d = 0; d < 4; d++) {
      int x = actual % MW + dx[d], y = actual / MW + dy[d];
      if (x < 0 || x >= MW || y < 0 || y >= MH || mapa[y][x] == '#') continue;
      int v = y * MW + x;
      if (previo[v] != -1) continue;
      previo[v] = actual;
      cola[fin++] = v;
    }
  }
  if (previo[meta] == -1) return;
  for (int v = meta; ; v = previo[v]) {
    ruta[largo++] = v;
    if (v == inicio) break;
  }
  for (int i = 0; i < largo / 2; i++) {
    int t = ruta[i];
    ruta[i] = ruta[largo - 1 - i];
    ruta[largo - 1 - i] = t;
  }
}

void moverJugador() {
  if (!DEMO) {
    int jx = analogRead(JOY_X), jy = analogRead(JOY_Y);
    if (jx < 1300) angulo -= 0.09f;
    if (jx > 2800) angulo += 0.09f;
    if (jy < 1300) avanzar(0.07f);
    if (jy > 2800) avanzar(-0.06f);
    return;
  }
  if (largo < 2) return;
  int c = ruta[indice];
  float tx = c % MW + 0.5f, ty = c / MW + 0.5f;
  float dx = tx - px, dy = ty - py;
  float dist = sqrtf(dx * dx + dy * dy);
  if (dist < 0.06f) {
    px = tx; py = ty;
    if (indice == largo - 1) sentido = -1;
    if (indice == 0) sentido = 1;
    indice += sentido;
    return;
  }
  float giro = atan2f(dy, dx) - angulo;
  while (giro > PI) giro -= 2 * PI;
  while (giro < -PI) giro += 2 * PI;
  angulo += constrain(giro, -0.12f, 0.12f);
  if (fabsf(giro) < 0.14f) {
    float paso = min(0.06f, dist);
    // Avanzar hacia el centro de la celda.
    float nx = px + dx / dist * paso, ny = py + dy / dist * paso;
    if (libre(nx, ny)) { px = nx; py = ny; }
  }
}

void dibujarEscenario() {
  video.fillScreen(NEGRO);
  for (int y = 112; y < 220; y += 4)
    video.fillRect(0, y, 256, min(4, 220 - y),
                   y > 178 ? VERDE_OSCURO : 0x04);
  for (int x = -256; x <= 512; x += 32)
    video.drawLine(128, 112, x, 219, VERDE_OSCURO);
  for (int i = 1; i <= 7; i++) {
    int y = 112 + i * i * 106 / 49;
    video.drawFastHLine(0, y, 256, VERDE_OSCURO);
  }
}

// Lluvia al fondo; las paredes se dibujan despu?s y la ocultan.
void dibujarLluvia() {
  for (int col = 0; col < 32; col++) {
    uint32_t semilla = ruido(col + 17);
    int velocidad = 2 + (semilla % 4);
    int cabeza = ((cuadro / 3 * velocidad + (semilla % 250)) % 260);
    int x = col * 8 + 2;
    for (int cola = 0; cola < 9; cola++) {
      int y = cabeza - cola * 7;
      if (y < 24 || y > 214) continue;
      int letra = ruido(semilla + cola * 31 + cuadro / 12) & 15;
      uint8_t color = cola == 0 ? BLANCO_VERDE :
                      cola < 3 ? VERDE_CLARO :
                      cola < 6 ? VERDE : VERDE_OSCURO;
      dibujarGlifo(x, y, letra, color);
    }
  }
}

void render3D() {
  float dirX = cosf(angulo), dirY = sinf(angulo);
  float planoX = -dirY * 0.66f, planoY = dirX * 0.66f;
  for (int x = 0; x < 256; x += 2) {
    float camX = 2.0f * x / 256.0f - 1.0f;
    float rx = dirX + planoX * camX, ry = dirY + planoY * camX;
    int mx = (int)px, my = (int)py;
    float delX = fabsf(rx) < 0.00001f ? 1e20f : fabsf(1 / rx);
    float delY = fabsf(ry) < 0.00001f ? 1e20f : fabsf(1 / ry);
    int sx = rx < 0 ? -1 : 1, sy = ry < 0 ? -1 : 1;
    float ladoX = (rx < 0 ? px - mx : mx + 1.0f - px) * delX;
    float ladoY = (ry < 0 ? py - my : my + 1.0f - py) * delY;
    int lado = 0;
    for (int paso = 0; paso < 32; paso++) {
      if (ladoX < ladoY) { ladoX += delX; mx += sx; lado = 0; }
      else { ladoY += delY; my += sy; lado = 1; }
      if (mx < 0 || mx >= MW || my < 0 || my >= MH) break;
      if (mapa[my][mx] == '#') break;
    }
    float dist = max(0.1f, lado == 0 ? ladoX - delX : ladoY - delY);
    float impacto = lado == 0 ? py + dist * ry : px + dist * rx;
    impacto -= floorf(impacto);
    int tx = (int)(impacto * 64);
    int altura = constrain((int)(155.0f / dist), 1, 1600);
    int arriba = 112 - altura / 2;
    int inicio = max(24, arriba), fin = min(220, arriba + altura);

    // Cada columna de la pared tiene una secuencia que baja.
    uint32_t semilla = ruido((uint32_t)(mx * 173 + my * 31 + lado * 71));
    int columna = tx / 8;
    int fase = (cuadro / (4 + (columna & 3)) + (semilla & 63)) % 64;
    for (int y = inicio; y < fin; y += 2) {
      int ty = ((y - arriba) * 64 / altura + 64 - fase) & 63;
      int fila = ty / 8;
      int gx = (tx % 8) / 2;
      int gy = (ty % 8) * 5 / 8;
      int letra = ruido(semilla + columna * 97 + fila * 13 + cuadro / 24) & 15;
      bool tinta = pixelGlifo(letra, gx, gy);
      uint8_t color = NEGRO;
      if (tinta) {
        int brillo = (fila + columna * 3 + (cuadro / 6)) & 7;
        color = brillo == 0 ? BLANCO_VERDE :
                brillo < 3 ? VERDE_CLARO : VERDE;
        if (dist > 5 || lado == 1) color = VERDE;
        if (dist > 8) color = VERDE_OSCURO;
      }
      // Fondo oscuro opaco para mantener legible la pared.
      video.fillRect(x, y, 2, min(2, fin - y), color);
    }
  }
}

void dibujarMapa() {
  const int tam = 3, ox = 211, oy = 30;
  video.fillRect(207, 26, 43, 44, NEGRO);
  for (int y = 0; y < MH; y++)
    for (int x = 0; x < MW; x++)
      if (mapa[y][x] == '#')
        video.fillRect(ox + x * tam, oy + y * tam, 2, 2, VERDE);
  video.fillCircle(ox + (int)(px * tam), oy + (int)(py * tam), 2, BLANCO_VERDE);
}

void dibujarHUD() {
  video.fillRect(0, 0, 256, 24, NEGRO);
  video.setTextSize(2);
  video.setTextColor(VERDE_CLARO);
  video.setCursor(6, 4);
  video.print("MATRIX MAZE");
  video.setTextSize(1);
  video.setTextColor(VERDE);
  video.setCursor(196, 8);
  video.print("LVL 01");
  video.drawFastHLine(0, 23, 256, VERDE);
  video.fillRect(0, 220, 256, 20, NEGRO);
  video.drawFastHLine(0, 220, 256, VERDE);
  video.setTextColor(VERDE_CLARO);
  video.setCursor(5, 227);
  video.print("SYSTEM ONLINE");
  video.setCursor(174, 227);
  video.print("3D GRID");
}

void setup() {
  video.begin();
  video.setTextWrap(false);
  crearRuta();
}

void loop() {
  video.waitForFrame();
  cuadro++;
  if (cuadro % 3 != 0) return;
  moverJugador();
  dibujarEscenario();
  dibujarLluvia();
  render3D();
  dibujarMapa();
  dibujarHUD();
}
