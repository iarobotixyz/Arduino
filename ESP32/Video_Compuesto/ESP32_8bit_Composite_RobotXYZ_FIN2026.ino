#include <ESP_8_BIT_GFX.h>

ESP_8_BIT_GFX video(true, 8); // NTSC

#define BOTON_FUEGOS 32
#define BOTON_COLOR  33

const uint8_t colores[] = {
  0xE0, 0xFC, 0x1C, 0x1F,
  0xE3, 0x83, 0xFF, 0xF0
};

struct Nieve {
  int x, y, velocidad;
};

struct Particula {
  float x, y, vx, vy;
  int vida;
  uint8_t color;
};

const int NIEVE = 65;
const int PARTICULAS = 100;

Nieve nieve[NIEVE];
Particula chispas[PARTICULAS];

uint32_t cuadro = 0;
uint32_t inicio;

int siguiente = 0;
int temaManual = 0;

bool botonAnterior = false;
bool colorAnterior = false;

unsigned long ultimoBoton = 0;
unsigned long ultimoColor = 0;

// -------------------------------
// Crear fuegos artificiales
// -------------------------------

void explotar(int x, int y) {
  uint8_t color = colores[random(8)];

  for (int i = 0; i < 30; i++) {
    Particula &p = chispas[siguiente];

    float angulo = random(628) / 100.0f;
    float fuerza = random(12, 35) / 10.0f;

    p.x = x;
    p.y = y;

    p.vx = cosf(angulo) * fuerza;
    p.vy = sinf(angulo) * fuerza;

    p.vida = random(20, 45);
    p.color = color;

    siguiente = (siguiente + 1) % PARTICULAS;
  }
}

void actualizarFuegos() {
  for (int i = 0; i < PARTICULAS; i++) {
    Particula &p = chispas[i];

    if (p.vida <= 0) continue;

    p.x += p.vx;
    p.y += p.vy;

    p.vx *= 0.98f;
    p.vy += 0.055f;

    p.vida--;
  }
}

void dibujarFuegos() {
  for (int i = 0; i < PARTICULAS; i++) {
    Particula &p = chispas[i];

    if (p.vida <= 0) continue;

    int x = (int)p.x;
    int y = (int)p.y;

    if (x < 0 || x > 255 ||
        y < 76 || y > 209) continue;

    video.drawPixel(x, y, p.color);

    if (p.vida > 15) {
      video.drawPixel(x + 1, y, p.color);
      video.drawPixel(x, y + 1, 0xFF);
    }
  }
}

// -------------------------------
// Paisaje navideño
// -------------------------------

void dibujarCielo(int tema) {
  uint8_t cielo = tema ? 0x42 : 0x02;
  uint8_t horizonte = tema ? 0x62 : 0x22;

  video.fillScreen(cielo);
  video.fillRect(0, 90, 256, 120, horizonte);
  video.fillRect(0, 155, 256, 55, 0x24);

  // Estrellas brillantes
  for (int i = 0; i < 45; i++) {
    int x = (i * 71 + 19) % 256;
    int y = 8 + (i * 37) % 155;

    uint8_t c = ((cuadro / 8 + i) % 4 == 0)
                ? 0xFC : 0xFF;

    video.drawPixel(x, y, c);

    if (i % 9 == 0) {
      video.drawFastHLine(x - 2, y, 5, c);
      video.drawFastVLine(x, y - 2, 5, c);
    }
  }

  // Montañas nevadas
  video.fillTriangle(0, 199, 48, 143,
                     107, 199, 0x49);

  video.fillTriangle(64, 199, 132, 151,
                     201, 199, 0x49);

  video.fillTriangle(154, 199, 218, 142,
                     255, 199, 0x49);

  video.fillTriangle(32, 162, 48, 143,
                     65, 162, 0xFF);

  video.fillTriangle(114, 164, 132, 151,
                     150, 164, 0xFF);

  video.fillTriangle(200, 160, 218, 142,
                     234, 160, 0xFF);

  // Suelo de nieve
  video.fillRect(0, 200, 256, 40, 0xBF);
  video.fillRect(0, 210, 256, 30, 0xFF);
}

// -------------------------------
// Arbol de Navidad
// -------------------------------

void arbol(int x, int y, int escala) {
  int s = escala;

  // Tronco
  video.fillRect(x - 2*s, y - 7*s,
                 4*s, 7*s, 0xA8);

  // Ramas
  for (int k = 0; k < 3; k++) {
    int punta = y - (37 - k*10)*s;
    int base = y - (20 - k*7)*s;
    int ancho = (8 + k*4)*s;

    video.fillTriangle(
      x, punta,
      x - ancho, base,
      x + ancho, base,
      0x1C
    );

    video.drawLine(
      x - ancho, base,
      x, punta, 0x0C
    );
  }

  // Estrella superior
  int sy = y - 39*s;

  video.fillCircle(x, sy, 2*s, 0xFC);
  video.drawFastHLine(x - 4*s, sy, 8*s + 1, 0xFC);
  video.drawFastVLine(x, sy - 4*s, 8*s + 1, 0xFC);

  // Luces intermitentes
  for (int i = 0; i < 12; i++) {
    int fila = i / 4;
    int columna = i % 4;

    int lx = x + (columna * 4 - 6)*s
               * (fila + 1) / 2;

    int ly = y - (30 - fila*9)*s;

    uint8_t c = colores[
      (i + cuadro / 6) % 8
    ];

    video.fillCircle(lx, ly, s, c);
  }
}

// -------------------------------
// Nieve animada
// -------------------------------

void moverNieve() {
  for (int i = 0; i < NIEVE; i++) {
    nieve[i].y += nieve[i].velocidad;

    if ((cuadro + i) % 7 == 0) {
      nieve[i].x++;
    }

    if (nieve[i].x > 255) {
      nieve[i].x = 0;
    }

    if (nieve[i].y > 208) {
      nieve[i].y = 0;
      nieve[i].x = random(256);
    }
  }
}

void dibujarNieve() {
  for (int i = 0; i < NIEVE; i++) {
    int x = nieve[i].x;
    int y = nieve[i].y;

    if (y < 74) continue;

    video.drawPixel(x, y, 0xFF);

    if (nieve[i].velocidad == 3) {
      video.drawPixel(x + 1, y, 0xFF);
      video.drawPixel(x, y + 1, 0xFF);
    }
  }
}

// -------------------------------
// Interfaz de videojuego
// -------------------------------

void dibujarTitulo(bool nuevoAnio, int cuenta) {
  video.fillRect(0, 0, 256, 72, 0x00);

  video.setTextSize(1);
  video.setTextColor(0xFC);
  video.setCursor(59, 4);
  video.print("ROBOTXYZ FESTIVAL");

  // Los dos años
  video.setTextSize(2);

  video.setTextColor(
    nuevoAnio ? 0x49 : 0xFF
  );

  video.setCursor(26, 17);
  video.print("2026");

  video.setTextColor(0xFC);
  video.setCursor(103, 17);
  video.print(">");

  video.setTextColor(
    nuevoAnio ? 0x1C : 0x49
  );

  video.setCursor(158, 17);
  video.print("2027");

  video.setTextSize(1);
  video.setTextColor(0xFF);

  if (nuevoAnio) {
    video.setCursor(65, 45);
    video.print("FELIZ ANO NUEVO!");
  } else {
    video.setCursor(74, 45);
    video.print("FELIZ NAVIDAD!");
  }

  video.setTextColor(0xFC);
  video.setCursor(83, 57);

  if (nuevoAnio) {
    video.print("BIENVENIDO 2027");
  } else {
    video.print("CUENTA: ");
    video.print(cuenta);
    video.print(" s");
  }

  video.drawFastHLine(0, 70, 256, 0xE0);
  video.drawFastHLine(0, 71, 256, 0xFC);
}

void dibujarMarcador() {
  video.fillRect(0, 221, 256, 19, 0x00);

  video.drawFastHLine(0, 220, 256, 0xFC);

  video.setTextSize(1);
  video.setTextColor(0x1C);
  video.setCursor(5, 227);
  video.print("ROBOTXYZ");

  video.setTextColor(0xFF);
  video.setCursor(82, 227);
  video.print("XMAS ARCADE");

  video.setTextColor(0xFC);
  video.setCursor(183, 227);
  video.print("2026/27");
}

// -------------------------------
// Botones opcionales
// -------------------------------

void leerBotones() {
  bool fuegos = digitalRead(BOTON_FUEGOS) == LOW;
  bool color = digitalRead(BOTON_COLOR) == LOW;

  if (fuegos && !botonAnterior &&
      millis() - ultimoBoton > 180) {

    explotar(random(35, 221), random(95, 160));
    ultimoBoton = millis();
  }

  if (color && !colorAnterior &&
      millis() - ultimoColor > 180) {

    temaManual = !temaManual;
    ultimoColor = millis();
  }

  botonAnterior = fuegos;
  colorAnterior = color;
}

// -------------------------------
// Inicio
// -------------------------------

void setup() {
  pinMode(BOTON_FUEGOS, INPUT_PULLUP);
  pinMode(BOTON_COLOR, INPUT_PULLUP);

  video.begin();
  video.setTextWrap(false);

  randomSeed(esp_random());

  for (int i = 0; i < NIEVE; i++) {
    nieve[i].x = random(256);
    nieve[i].y = random(210);
    nieve[i].velocidad = random(1, 4);
  }

  for (int i = 0; i < PARTICULAS; i++) {
    chispas[i].vida = 0;
  }

  inicio = millis();
}

// -------------------------------
// Bucle principal
// -------------------------------

void loop() {
  video.waitForFrame();

  cuadro++;

  // Reducir carga del ESP32
  if (cuadro % 2 != 0) return;

  leerBotones();

  // Ciclo de 20 segundos
  uint32_t tiempo = (millis() - inicio) % 20000;

  bool nuevoAnio = tiempo >= 15000;

  int cuenta = 15 - tiempo / 1000;

  // Fuegos automaticos
  if (cuadro % 40 == 0) {
    explotar(
      random(30, 226),
      random(95, 155)
    );
  }

  // Celebracion al llegar 2027
  if (nuevoAnio && cuadro % 12 == 0) {
    explotar(
      random(20, 236),
      random(92, 160)
    );
  }

  moverNieve();
  actualizarFuegos();

  // Dibujar escena
  dibujarCielo(nuevoAnio ^ temaManual);

  arbol(24, 216, 1);
  arbol(63, 213, 1);
  arbol(194, 213, 1);
  arbol(232, 216, 1);

  dibujarFuegos();
  dibujarNieve();

  dibujarTitulo(nuevoAnio, cuenta);
  dibujarMarcador();
}