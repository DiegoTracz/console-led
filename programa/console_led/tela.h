// Do quadro aos bits que vão no fio: a ordem das matrizes, a curva do olho, o brilho e o teto da fonte.
#pragma once
#include "base.h"

constexpr int PAINEIS = 4, LED = 8, LEDS = N * N;
constexpr int SILENCIO = 100;                          // bytes em zero no fim: 320 µs com a linha baixa, e o LED mostra
constexpr int PULSOS = 1 + LEDS * 9 + SILENCIO;        // cada bit vira três

// Uma matriz de 8 x 8 na fila dos dados. Canto, de quem olha do sul: 0 alto esquerda, 1 alto direita, 2 baixo esquerda, 3 baixo direita.
struct Painel {
  uint8_t canto, giro, espelho;
};

struct Ajustes {
  Painel paineis[PAINEIS] = {{0, 0, 0}, {1, 0, 0}, {2, 0, 0}, {3, 0, 0}};
  uint8_t brilho = 40;                                 // de 5 a 100
  uint8_t fonte = 3;                                   // ampères
  uint8_t som = 1;
};

// Para cada LED da fila, que ponto do quadro ele mostra (y * 16 + x). Dentro da matriz a fila vai em zigue-zague, e o primeiro
// LED fica no alto à direita: é como são as flexíveis de 8 x 8 medidas na bancada. As outras se acertam com giro e espelho.
inline void ordenar(const Painel *paineis, uint8_t *ponto) {
  for (int m = 0; m < PAINEIS; m++) {
    const Painel &p = paineis[m];
    for (int i = 0; i < LED; i++) {
      for (int j = 0; j < LED; j++) {
        int linha = i, coluna = j;                     // desfaz o giro, no sentido do relógio
        for (int g = 0; g < p.giro; g++) {
          int l = linha;
          linha = LED - 1 - coluna;
          coluna = l;
        }
        if (p.espelho) coluna = LED - 1 - coluna;
        int fila = linha * LED + (linha % 2 ? coluna : LED - 1 - coluna);
        int y = N - 1 - (i + (p.canto / 2) * LED), x = j + (p.canto % 2) * LED;
        ponto[m * LED * LED + fila] = y * N + x;
      }
    }
  }
}

// 768 bytes, G R B de cada LED. O LED é linear e o olho não, daí a curva. Se a soma passa do que a fonte dá, tudo escurece junto.
inline void acender(const Quadro &q, const uint8_t *ponto, const Ajustes &a, uint8_t *grb) {
  constexpr float RESERVA = 500, PARADO = 1, CHEIO = 20;                      // mA: da ESP32 com Wi-Fi, de um LED apagado e de cada cor no máximo
  static float v[LEDS * 3];
  float soma = 0;
  for (int i = 0; i < LEDS; i++) {
    const Cor &c = q.p[ponto[i] / N][ponto[i] % N];
    const float cores[3] = {c.g, c.r, c.b};
    float forte = 0;
    for (int k = 0; k < 3; k++) {
      float x = cores[k] < 0 ? 0 : cores[k] > 1 ? 1 : cores[k];
      v[i * 3 + k] = powf(x, 2.2f) * 255 * a.brilho / 100;
      forte = fmaxf(forte, v[i * 3 + k]);
    }
    for (int k = 0; k < 3; k++) {
      if (forte > 0 && forte < 2) v[i * 3 + k] *= 2 / forte;                  // aceso fraco não some no brilho baixo
      soma += v[i * 3 + k];
    }
  }
  float teto = a.fonte * 1000 - RESERVA - PARADO * LEDS, pede = soma / 255 * CHEIO;
  float corta = pede > teto ? teto / pede : 1;
  for (int i = 0; i < LEDS * 3; i++) grb[i] = uint8_t(v[i] * corta + (corta < 1 ? 0 : .5f));
}

// Cada bit vira três no SPI a 2,5 MHz: 100 é zero e 110 é um. Começa e termina com a linha baixa.
inline void pulsar(const uint8_t *grb, uint8_t *saida) {
  memset(saida, 0, PULSOS);
  for (int i = 0; i < LEDS * 3; i++) {
    uint32_t v = 0;
    for (int b = 7; b >= 0; b--) v = v << 3 | (grb[i] >> b & 1 ? 6 : 4);
    saida[1 + i * 3] = v >> 16;
    saida[2 + i * 3] = v >> 8;
    saida[3 + i * 3] = v;
  }
}
