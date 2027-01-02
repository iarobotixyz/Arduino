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

// Dibujo por tramos solidos, recortado a la pantalla.
void dibujar(int x, int y, int numero, uint8_t color, bool frontal) {
  int filas = frontal ? 7 : 5;
  int columnas = frontal ? 5 : 3;
  int escala = frontal ? 3 : 2;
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
        video.fillRect(x + inicio * escala, y0,
                       (col - inicio) * escala, y1 - y0, color);
        inicio = -1;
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
    for (int j = 0; j < f.largo; j++) {
      int y = f.y - j * paso;
      if (y >= ALTO || y + 21 <= 0) continue;
      int n = mezclar(i * 65537U + f.ciclo * 8191U + j * 137U) % TOTAL;
      uint8_t color = j == 0 ? 0x7D :
                      j < 3 ? 0x1C :
                      j < f.largo / 2 ? 0x18 :
                      j < f.largo - 2 ? 0x10 : 0x08;
      // Ocultar el fondo bajo el caracter grande para conservar su forma.
      int y0 = max(0, y - 1), y1 = min(ALTO, y + 22);
      if (y1 > y0) video.fillRect(x - 1, y0, 17, y1 - y0, NEGRO);
      dibujar(x, y, n, color, true);
    }
  }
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
}

