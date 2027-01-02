#include <ESP_8_BIT_GFX.h>

ESP_8_BIT_GFX video(true, 8); // NTSC, RGB332

const int ANCHO = 256, ALTO = 240;
const int COLUMNAS = 16;
const int PASO_Y = 20;
const int ESCALA = 2;
// Activar solo para comprobar la señal de video.
const bool PRUEBA_VIDEO = false;

// Glifos compactos. Cada fila usa 5 bits.
// Se dibujan con bloques de 2 x 2 para mejorar la claridad.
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

// Colores planos, sin tramado ni suavizado por puntos.
const uint8_t NEGRO = 0x00;
const uint8_t PUNTA = 0x7D;
const uint8_t VERDE_BRILLANTE = 0x1C;
const uint8_t VERDE_MEDIO = 0x18;
const uint8_t VERDE_TENUE = 0x10;
const uint8_t VERDE_FINAL = 0x08;

uint32_t mezclar(uint32_t n) {
  n ^= n >> 16; n *= 0x7feb352dU;
  n ^= n >> 15; n *= 0x846ca68bU;
  return n ^ (n >> 16);
}

struct Columna {
  int y, velocidad, largo;
  uint32_t ciclo;
};
Columna lluvia[COLUMNAS];
uint32_t cuadro = 0;

void reiniciar(int i) {
  Columna &c = lluvia[i];
  c.ciclo++;
  uint32_t n = mezclar(i * 7919U + c.ciclo * 104729U);
  c.velocidad = 2 + (n % 3) * 2;
  c.largo = 5 + (n >> 5) % 7;
  c.y = -14 - (int)((n >> 12) % 160);
}

// Recorta al borde superior e inferior. Cada tramo es un rectangulo solido.
void dibujarLetra(int x, int y, int numero, uint8_t color) {
  for (int fila = 0; fila < 7; fila++) {
    int y0 = y + fila * ESCALA;
    int y1 = y0 + ESCALA;
    if (y0 < 0) y0 = 0;
    if (y1 > ALTO) y1 = ALTO;
    if (y0 >= y1) continue;

    int inicio = -1;
    for (int col = 0; col <= 5; col++) {
      bool activo = col < 5 && (letras[numero][fila] & (1 << (4 - col)));
      if (activo && inicio < 0) inicio = col;
      if (!activo && inicio >= 0) {
        video.fillRect(x + inicio * ESCALA, y0,
                       (col - inicio) * ESCALA, y1 - y0, color);
        inicio = -1;
      }
    }
  }
}

void setup() {
  video.begin();
  video.fillScreen(NEGRO);
  for (int i = 0; i < COLUMNAS; i++) {
    reiniciar(i);
    lluvia[i].y = (int)(mezclar(i + 1234U) %
      (ALTO + lluvia[i].largo * PASO_Y)) - lluvia[i].largo * PASO_Y / 2;
  }
}

void loop() {
  video.waitForFrame();
  if (PRUEBA_VIDEO) {
    video.fillScreen(NEGRO);
    video.fillRect(64, 60, 128, 120, VERDE_BRILLANTE);
    return;
  }
  cuadro++;
  if (cuadro % 3 != 0) return;

  video.fillScreen(NEGRO);
  for (int i = 0; i < COLUMNAS; i++) {
    Columna &c = lluvia[i];
    c.y += c.velocidad;
    if (c.y - c.largo * PASO_Y > ALTO) reiniciar(i);

    int x = i * 16 + 3;
    for (int j = 0; j < c.largo; j++) {
      int y = c.y - j * PASO_Y;
      if (y >= ALTO || y + 14 <= 0) continue;

      // Mantener cada letra estable durante su recorrido.
      int numero = mezclar(i * 65537U + c.ciclo * 8191U + j * 137U) % TOTAL;
      uint8_t color = j == 0 ? PUNTA :
                      j < 3 ? VERDE_BRILLANTE :
                      j < c.largo / 2 ? VERDE_MEDIO :
                      j < c.largo - 2 ? VERDE_TENUE : VERDE_FINAL;
      dibujarLetra(x, y, numero, color);
    }
  }
}
