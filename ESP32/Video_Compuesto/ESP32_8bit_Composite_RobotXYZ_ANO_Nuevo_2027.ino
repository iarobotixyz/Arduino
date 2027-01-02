#include <ESP_8_BIT_GFX.h>
#include <math.h>

ESP_8_BIT_GFX video(true, 8); // NTSC

#define BOTON_FUEGOS 32

const uint8_t ROJO = 0xE0;
const uint8_t DORADO = 0xF8;
const uint8_t VERDE = 0x1C;
const uint8_t BLANCO = 0xFF;
const uint8_t NEGRO = 0x00;

const uint8_t luces[] = {
  0xE0, 0xFC, 0x1C, 0xFF, 0xF8, 0xE3
};

const uint8_t fondos[] = {
  0x20, 0x60, 0xA0, 0x60,
  0x08, 0x10, 0x18, 0x08
};

struct Copo {
  int x, y, velocidad;
};

struct Fuego {
  float x, y, vx, vy;
  int vida;
  uint8_t color;
};

const int NC = 75;
const int NF = 90;

Copo nieve[NC];
Fuego fuego[NF];

uint32_t inicio;
uint32_t cuadro = 0;
int siguiente = 0;
bool botonAnterior = false;

// Mezcla de colores RGB332
uint8_t mezclar(uint8_t a, uint8_t b, int t) {
  int r = (((a >> 5) & 7) * (32 - t)
         + ((b >> 5) & 7) * t) / 32;

  int g = (((a >> 2) & 7) * (32 - t)
         + ((b >> 2) & 7) * t) / 32;

  int z = ((a & 3) * (32 - t)
         + (b & 3) * t) / 32;

  return (r << 5) | (g << 2) | z;
}

// Fuegos artificiales
void explosion(int x, int y) {
  uint8_t color = luces[random(6)];

  for (int i = 0; i < 30; i++) {
    Fuego &p = fuego[siguiente];

    float angulo = i * 6.28318f / 30;
    float fuerza = random(10, 28) / 10.0f;

    p.x = x;
    p.y = y;
    p.vx = cosf(angulo) * fuerza;
    p.vy = sinf(angulo) * fuerza;
    p.vida = random(25, 45);
    p.color = color;

    siguiente = (siguiente + 1) % NF;
  }
}

void actualizarFuegos() {
  for (int i = 0; i < NF; i++) {
    Fuego &p = fuego[i];

    if (p.vida <= 0) continue;

    p.x += p.vx;
    p.y += p.vy;
    p.vx *= 0.97f;
    p.vy += 0.045f;
    p.vida--;
  }
}

void dibujarFuegos() {
  for (int i = 0; i < NF; i++) {
    Fuego &p = fuego[i];

    if (p.vida <= 0) continue;

    int x = (int)p.x;
    int y = (int)p.y;

    if (x < 1 || x > 253 ||
        y < 12 || y > 215) continue;

    video.drawPixel(x, y, p.color);

    if (p.vida > 12) {
      video.drawPixel(x + 1, y, BLANCO);
      video.drawPixel(x, y + 1, p.color);
    }
  }
}

// Fondo animado rojo, verde y dorado
void dibujarFondo() {
  int fase = (cuadro / 3) % 256;

  for (int y = 0; y < 220; y += 8) {
    int pos = (fase + y / 5) % 256;
    int indice = pos / 32;
    int mezcla = pos % 32;

    uint8_t c = mezclar(
      fondos[indice],
      fondos[(indice + 1) % 8],
      mezcla
    );

    video.fillRect(0, y, 256, 8, c);
  }

  // Estrellas parpadeantes
  for (int i = 0; i < 40; i++) {
    int x = (i * 71 + 13) % 256;
    int y = 12 + (i * 37) % 180;

    uint8_t c = ((cuadro / 8 + i) % 3 == 0)
                ? DORADO : BLANCO;

    video.drawPixel(x, y, c);

    if (i % 8 == 0) {
      video.drawFastHLine(x - 2, y, 5, c);
      video.drawFastVLine(x, y - 2, 5, c);
    }
  }
}

// Árbol navideño
void arbol(int x, int y, int s) {
  video.fillRect(
    x - 2*s, y - 6*s,
    4*s, 6*s, 0xA8
  );

  for (int k = 0; k < 3; k++) {
    int punta = y - (38 - k*10)*s;
    int base = y - (20 - k*7)*s;
    int ancho = (8 + k*4)*s;

    video.fillTriangle(
      x, punta,
      x - ancho, base,
      x + ancho, base,
      VERDE
    );

    video.drawLine(
      x - ancho, base,
      x, punta, 0x0C
    );
  }

  // Estrella dorada
  int estrellaY = y - 40*s;

  video.fillCircle(x, estrellaY, 2*s, DORADO);
  video.drawFastHLine(
    x - 4*s, estrellaY, 8*s + 1, DORADO
  );
  video.drawFastVLine(
    x, estrellaY - 4*s, 8*s + 1, DORADO
  );

  // Luces de colores
  for (int i = 0; i < 9; i++) {
    int fila = i / 3;
    int lx = x + ((i % 3) - 1) * (3 + fila*3)*s;
    int ly = y - (29 - fila*9)*s;

    video.fillCircle(
      lx, ly, s,
      luces[(i + cuadro / 5) % 6]
    );
  }
}

// Nieve en movimiento
void moverNieve() {
  for (int i = 0; i < NC; i++) {
    nieve[i].y += nieve[i].velocidad;

    if ((cuadro + i) % 6 == 0) {
      nieve[i].x++;
    }

    if (nieve[i].x >= 256)
      nieve[i].x = 0;

    if (nieve[i].y >= 220) {
      nieve[i].y = 0;
      nieve[i].x = random(256);
    }
  }
}

void dibujarNieve() {
  for (int i = 0; i < NC; i++) {
    int x = nieve[i].x;
    int y = nieve[i].y;

    video.drawPixel(x, y, BLANCO);

    if (nieve[i].velocidad == 3 && x < 255) {
      video.drawPixel(x + 1, y, BLANCO);
    }
  }
}

// Texto grande con borde y colores por letra
void textoNeon(const char *texto,
               int x, int y, int tam) {
  video.setTextSize(tam);
  video.setTextWrap(false);

  for (int i = 0; texto[i] != '\0'; i++) {
    int px = x + i * 6 * tam;

    // Borde oscuro
    video.setTextColor(NEGRO);

    for (int oy = -2; oy <= 2; oy += 2) {
      for (int ox = -2; ox <= 2; ox += 2) {
        video.setCursor(px + ox, y + oy);
        video.print(texto[i]);
      }
    }

    // Rojo, dorado y blanco cambiantes
    uint8_t c;

    switch ((cuadro / 12 + i) % 3) {
      case 0: c = DORADO; break;
      case 1: c = BLANCO; break;
      default: c = ROJO; break;
    }

    video.setTextColor(c);
    video.setCursor(px, y);
    video.print(texto[i]);
  }
}

// Marco de luces navideñas
void dibujarLuces() {
  for (int x = 5; x < 256; x += 10) {
    uint8_t c = luces[
      (x / 10 + cuadro / 5) % 6
    ];

    video.fillCircle(x, 4, 2, c);
    video.fillCircle(x, 218, 2, c);
  }
}

// Pantalla principal
void dibujarTitulo(bool final, int cuenta) {
  video.fillRect(0, 9, 256, 64, 0x20);

  video.setTextSize(1);
  video.setTextColor(DORADO);
  video.setCursor(74, 12);
  video.print("FESTIVAL NAVIDENO");

  // Años grandes
  textoNeon("2026", 26, 30, 3);
  textoNeon("-", 116, 30, 3);
  textoNeon("2027", 157, 30, 3);

  video.setTextSize(1);
  video.setTextColor(DORADO);

  if (!final) {
    video.setCursor(77, 60);
    video.print("FELIZ ANO NUEVO!");
  } else {
    video.setCursor(68, 60);
    video.print("GRAN CELEBRACION!");
  }

  video.drawFastHLine(0, 72, 256, DORADO);
}

// Mostrar ROBOTXYZ al final
void mostrarFinal() {
  video.fillRoundRect(
    20, 100, 216, 53, 8, 0x40
  );

  video.drawRoundRect(
    20, 100, 216, 53, 8, DORADO
  );

  textoNeon("ROBOTXYZ", 32, 113, 4);

  video.setTextSize(1);
  video.setTextColor(BLANCO);
  video.setCursor(80, 145);
  video.print("FELIZ 2027!");
}

void setup() {
  pinMode(BOTON_FUEGOS, INPUT_PULLUP);

  video.begin();
  video.setTextWrap(false);

  for (int i = 0; i < NC; i++) {
    nieve[i].x = random(256);
    nieve[i].y = random(220);
    nieve[i].velocidad = random(1, 4);
  }

  for (int i = 0; i < NF; i++) {
    fuego[i].vida = 0;
  }

  inicio = millis();
}

void loop() {
  video.waitForFrame();
  cuadro++;

  // Aproximadamente 30 FPS en NTSC
  if (cuadro % 2 != 0) return;

  // Rutina de 24 segundos
  uint32_t tiempo = (millis() - inicio) % 24000;

  bool final = tiempo >= 18000;
  int cuenta = (18000 - (int)tiempo + 999) / 1000;

  // Fuegos automáticos
  if (cuadro % 40 == 0) {
    explosion(random(20, 236), random(85, 185));
  }

  // Más fuegos durante el final
  if (final && cuadro % 12 == 0) {
    explosion(random(20, 236), random(80, 190));
  }

  // Botón interactivo
  bool boton = digitalRead(BOTON_FUEGOS) == LOW;

  if (boton && !botonAnterior) {
    explosion(random(30, 226), random(85, 180));
  }

  botonAnterior = boton;

  moverNieve();
  actualizarFuegos();

  // Dibujar escena
  dibujarFondo();

  video.fillRect(0, 207, 256, 13, BLANCO);

  arbol(24, 216, 2);
  arbol(232, 216, 2);

  dibujarFuegos();
  dibujarNieve();
  dibujarTitulo(final, cuenta);

  if (final) {
    mostrarFinal();
  } else {
    // Mensaje central animado
    textoNeon("  ANO", 68, 99, 4);
    textoNeon(" NUEVO", 61, 130, 3);
  }

  dibujarLuces();

  // Barra inferior
  video.fillRect(0, 222, 256, 18, NEGRO);

  video.setTextSize(1);
  video.setTextColor(DORADO);
  video.setCursor(6, 228);
  video.print("ROBOTXYZ");

  video.setTextColor(BLANCO);
  video.setCursor(90, 228);

  if (final) {
    video.print("HAPPY NEW YEAR!");
  } else {
    video.print("CUENTA: ");
    video.print(cuenta);
    video.print(" s");
  }
}