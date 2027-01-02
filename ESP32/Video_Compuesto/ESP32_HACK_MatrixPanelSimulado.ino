#include <ESP_8_BIT_GFX.h>

ESP_8_BIT_GFX video(true, 8); // NTSC

const int ANCHO = 256, ALTO = 240;
const bool PRUEBA_VIDEO = false;
const uint8_t NEGRO = 0x00;

// Glifos de primer plano, 5 x 7.
const uint8_t letras[][7] = {
  {31,  1,  5,  5,  9, 17,  2}, // ?
  { 4, 31,  4, 31,  4,  4,  4}, // ?
  {17, 17, 17,  2,  4,  8, 16}, // ?
  { 4, 31,  4,  4, 10, 17,  0}, // ?
  {31,  1,  2,  4,  8, 16,  0}, // ?
  { 8, 31,  9, 10,  8,  8,  0}, // ?
  { 4, 31,  4,  4,  4,  4,  4}, // ?
  {17,  9,  5,  1,  2,  4,  8}, // ?
  {31,  4,  4,  4,  4,  8, 16}, // ?
  {31,  0, 31,  1,  1,  2,  4}, // ?
  { 2, 30,  4,  8,  8, 10,  4}, // ?
  {31,  1,  1,  2,  4,  8, 16}, // ?
  {14, 17, 19, 21, 25, 17, 14}, // 0
  { 4, 12,  4,  4,  4,  4, 14}, // 1
  {14, 17,  1,  2,  4,  8, 31}, // 2
  {30,  1,  1, 14,  1,  1, 30}, // 3
  { 2,  6, 10, 18, 31,  2,  2}, // 4
  {31, 16, 16, 30,  1, 17, 14}, // 5
  {14, 16, 16, 30, 17, 17, 14}, // 6
  {31,  1,  2,  4,  8,  8,  8}, // 7
  {14, 17, 17, 14, 17, 17, 14}, // 8
  {14, 17, 17, 15,  1,  1, 14}  // 9
};

const int TOTAL = sizeof(letras) / sizeof(letras[0]);

// Glifos simplificados del fondo, 3 x 5.
const uint8_t pequenos[][5] = {
  {7,1,3,5,4}, {2,7,2,7,2}, {5,5,1,2,4},
  {2,7,2,5,0}, {7,1,2,4,0}, {2,7,3,2,4},
  {7,1,7,1,4}, {5,1,2,4,0}, {7,2,2,2,4},
  {7,0,7,1,2}, {7,5,5,5,7}, {2,6,2,2,7},
  {7,1,7,4,7}, {5,5,7,1,1}, {7,4,7,1,7},
  {7,1,3,1,7}, {7,5,5,5,7}, {7,1,7,4,7}
};
const int TOTAL_PEQUENOS = sizeof(pequenos) / sizeof(pequenos[0]);

uint32_t mezclar(uint32_t n) {
  n ^= n >> 16; n *= 0x7feb352dU;
  n ^= n >> 15; n *= 0x846ca68bU;
  return n ^ (n >> 16);
}

struct Flujo {
  int y, velocidad, largo;
  uint32_t ciclo;
};
const int FONDO = 22, FRENTE = 12;
Flujo lejos[FONDO], cerca[FRENTE];
uint32_t cuadro = 0;

void reiniciarFlujo(int i, bool frontal) {
  Flujo &f = frontal ? cerca[i] : lejos[i];
  f.ciclo++;
  uint32_t n = mezclar(i * 7919U + f.ciclo * 104729U +
                      (frontal ? 50021U : 17U));
  f.velocidad = frontal ? 3 + 2 * (n % 3) : 1 + (n % 2);
  f.largo = frontal ? 5 + (n >> 5) % 6 : 7 + (n >> 5) % 12;
  f.y = -(int)((n >> 12) % (frontal ? 120 : 180)) - 20;
}

void rectVisible(int x, int y, int w, int h, uint8_t color) {
  int x0 = max(0, x), y0 = max(0, y);
  int x1 = min(256, x + w), y1 = min(ALTO, y + h);
  if (x1 > x0 && y1 > y0)
    video.fillRect(x0, y0, x1 - x0, y1 - y0, color);
}

// Estela vertical tenue, mas intensa cerca de la punta.
void estelaLuz(int x, int y, int largo, bool frontal) {
  int ancho = frontal ? 15 : 6;
  int largoLuz = frontal ? largo * 27 : largo * 13;
  for (int nivel = 0; nivel < 4; nivel++) {
    int d0 = nivel * largoLuz / 4;
    int d1 = (nivel + 1) * largoLuz / 4;
    int yy = y + (frontal ? 20 : 9) - d1;
    uint8_t c = frontal && nivel == 0 ? 0x0C :
                frontal && nivel == 1 ? 0x08 : 0x04;
    rectVisible(x + ancho / 2 - 1, yy, frontal ? 3 : 2, d1 - d0, c);
  }
}

// Dibujo por tramos, con halo verde alrededor de los caracteres cercanos.
void dibujar(int x, int y, int numero, uint8_t color, bool frontal) {
  int filas = frontal ? 7 : 5;
  int columnas = frontal ? 5 : 3;
  int escala = frontal ? 3 : 2;
  int pasadas = frontal ? 3 : 1;
  for (int pasada = 0; pasada < pasadas; pasada++) {
  for (int fila = 0; fila < filas; fila++) {
    int y0 = y + fila * escala, y1 = y0 + escala;
    if (y0 < 0) y0 = 0;
    if (y1 > ALTO) y1 = ALTO;
    if (y0 >= y1) continue;
    uint8_t bits = frontal ? letras[numero][fila] : pequenos[numero][fila];
    int inicio = -1;
    for (int col = 0; col <= columnas; col++) {
      bool activo = col < columnas && (bits & (1 << (columnas - 1 - col)));
      if (activo && inicio < 0) inicio = col;
      if (!activo && inicio >= 0) {
        int xx = x + inicio * escala;
        int ancho = (col - inicio) * escala;
        if (frontal && pasada < 2) {
          int radio = pasada == 0 ? 2 : 1;
          uint8_t halo = pasada == 0 ? 0x04 : (color == 0xDF ? 0x14 : 0x0C);
          rectVisible(xx - radio, y0 - radio, ancho + 2 * radio,
                      y1 - y0 + 2 * radio, halo);
        } else {
          rectVisible(xx, y0, ancho, y1 - y0, color);
        }
        inicio = -1;
      }
    }
  }
  }
}

void capaFondo() {
  for (int i = 0; i < FONDO; i++) {
    Flujo &f = lejos[i];
    f.y += f.velocidad;
    const int paso = 13;
    if (f.y - f.largo * paso > ALTO) reiniciarFlujo(i, false);
    int x = i * 11 + 3;
    estelaLuz(x, f.y, f.largo, false);
    for (int j = 0; j < f.largo; j++) {
      int y = f.y - j * paso;
      if (y >= ALTO || y + 10 <= 0) continue;
      int n = mezclar(i * 65537U + f.ciclo * 8191U + j * 137U) % TOTAL_PEQUENOS;
      uint8_t color = j == 0 ? 0x18 :
                      j < 4 ? 0x10 :
                      j < f.largo / 2 ? 0x0C : 0x08;
      dibujar(x, y, n, color, false);
    }
  }
}

void capaFrente() {
  for (int i = 0; i < FRENTE; i++) {
    Flujo &f = cerca[i];
    f.y += f.velocidad;
    const int paso = 27;
    if (f.y - f.largo * paso > ALTO) reiniciarFlujo(i, true);
    int x = i * 21 + 2;
    estelaLuz(x, f.y, f.largo, true);
    for (int j = 0; j < f.largo; j++) {
      int y = f.y - j * paso;
      if (y >= ALTO || y + 21 <= 0) continue;
      int n = mezclar(i * 65537U + f.ciclo * 8191U + j * 137U) % TOTAL;
      uint8_t color = j == 0 ? 0xDF :
                      j < 3 ? 0x1C :
                      j < f.largo / 2 ? 0x18 :
                      j < f.largo - 2 ? 0x10 : 0x08;
      dibujar(x, y, n, color, true);
    }
  }
}

// Datos exclusivamente ficticios para la maqueta visual.
const char *nombresDemo[] = {"NODO_ALFA", "NODO_BETA", "NODO_GAMMA"};
const char *cifradoDemo[] = {"WPA2", "WPA3", "WPA2"};
const int senalDemo[] = {-43, -62, -78};

void panelDemo() {
  const uint8_t VERDE = 0x1C, CLARO = 0xDF, TENUE = 0x0C;
  video.fillRect(13, 19, 230, 202, NEGRO);
  video.drawRect(13, 19, 230, 202, VERDE);
  video.fillRect(18, 24, 220, 24, 0x08);
  video.setTextSize(2);
  video.setTextColor(CLARO);
  video.setCursor(25, 28);
  video.print("MATRIX PANEL");
  video.setTextSize(1);
  video.setTextColor(VERDE);
  for (int i = 0; i < 3; i++) {
    int y = 53 + i * 48;
    video.drawRect(20, y, 216, 44, TENUE);
    video.setTextColor(CLARO);
    video.setCursor(26, y + 5);
    video.print(nombresDemo[i]);
    video.setTextColor(VERDE);
    video.setCursor(26, y + 21);
    video.print("CIFRADO ");
    video.print(cifradoDemo[i]);
    video.setCursor(173, y + 5);
    video.print(senalDemo[i]);
    video.print(" dBm");
    int barras = 5 - i * 2;
    for (int b = 0; b < 5; b++) {
      video.fillRect(175 + b * 10, y + 32 - b * 2, 7, 4 + b * 2,
                     b < barras ? VERDE : TENUE);
    }
  }
  video.setTextColor(VERDE);
  video.setCursor(25, 202);
  video.print("DATOS FICTICIOS / DEMO");
}

void setup() {
  video.begin();
  video.fillScreen(NEGRO);
  for (int i = 0; i < FONDO; i++) {
    reiniciarFlujo(i, false);
    lejos[i].y = (int)(mezclar(i + 1234U) % 440) - 100;
  }
  for (int i = 0; i < FRENTE; i++) {
    reiniciarFlujo(i, true);
    cerca[i].y = (int)(mezclar(i + 9876U) % 440) - 100;
  }
}

void loop() {
  video.waitForFrame();
  cuadro++;
  if (cuadro % 3 != 0) return;
  video.fillScreen(NEGRO);
  if (PRUEBA_VIDEO) {
    video.fillRect(64, 60, 128, 120, 0x1C);
    return;
  }
  capaFondo();
  capaFrente();
  panelDemo();
}

