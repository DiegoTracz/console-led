// O quadro de 16 x 16, as cores, o sorteio e o que a mesa espera de todo jogo.
// Aqui, em cobra.h, raquetes.h, mesa.h e tela.h não entra nada da ESP32: é o que os testes compilam no computador.
//
// O quadro é p[y][x], com y para CIMA: [0][0] é o canto de baixo à esquerda de quem senta no sul.
// Lado é onde a pessoa está: 0 sul, 1 leste, 2 norte, 3 oeste. Direção: 0 cima, 1 direita, 2 baixo, 3 esquerda.
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

constexpr int N = 16;
constexpr int LADOS = 4;
constexpr int DX[4] = {0, 1, 0, -1};
constexpr int DY[4] = {1, 0, -1, 0};

struct Cor {
  float r = 0, g = 0, b = 0;
  Cor operator*(float f) const { return {r * f, g * f, b * f}; }
};

constexpr Cor CORES[LADOS] = {{0, .43f, 1}, {1, .235f, .08f}, {.12f, .9f, .235f}, {1, .745f, 0}};
constexpr Cor ROSA = {1, .05f, .35f};    // o que não é de ninguém
constexpr Cor BRANCO = {1, 1, 1};

struct Quadro {
  Cor p[N][N];
  void limpar() { *this = Quadro(); }
  void por(int x, int y, Cor c) {
    if (x >= 0 && x < N && y >= 0 && y < N) p[y][x] = c;
  }
  // Ponto de uma imagem comum (linha 0 no alto), virada para quem está no lado.
  void porVirado(int lado, int coluna, int linha, Cor c) {
    switch (lado) {
      case 0: por(coluna, N - 1 - linha, c); break;
      case 1: por(linha, coluna, c); break;
      case 2: por(N - 1 - coluna, linha, c); break;
      default: por(N - 1 - linha, N - 1 - coluna, c);
    }
  }
  Cor naBorda(int lado, int i) const {
    return lado == 0 ? p[0][i] : lado == 1 ? p[i][N - 1] : lado == 2 ? p[N - 1][i] : p[i][0];
  }
  // Ponto i da borda de um lado; fundo é quantos pontos para dentro da mesa.
  void porNaBorda(int lado, int i, Cor c, int fundo = 0) {
    switch (lado) {
      case 0: por(i, fundo, c); break;
      case 1: por(N - 1 - fundo, i, c); break;
      case 2: por(i, N - 1 - fundo, c); break;
      default: por(fundo, i, c);
    }
  }
};

struct Som {
  uint16_t hz, ms, atraso;
};

// Os sons à espera de quem toca. Cheio, o mais novo se perde: é só um bipe.
struct Sons {
  Som fila[8];
  int quantos = 0;
  void por(uint16_t hz, uint16_t ms, uint16_t atraso = 0) {
    if (quantos < 8) fila[quantos++] = {hz, ms, atraso};
  }
};

struct Sorteio {
  uint32_t s = 1;
  void semear(uint32_t v) { s = v ? v : 1; }
  uint32_t proximo() {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return s;
  }
  int ate(int n) { return proximo() % n; }                                  // 0 a n - 1
  float entre(float a, float b) { return a + (b - a) * (proximo() % 10001) / 10000.f; }
};

class Jogo {                        // vive dentro da mesa, nunca é apagado por ponteiro
 public:
  // lados e robos são máscaras de bits; robô também está em lados
  virtual void iniciar(uint8_t lados, uint8_t robos, uint32_t semente) = 0;
  virtual void virar(int lado, int direcao) = 0;    // direção já na mesa
  virtual void soltar(int) {}
  virtual void sair(int lado) = 0;
  virtual void avancar(float dt) = 0;               // é chamado também depois do fim, para a última cena
  virtual bool acabou() const = 0;
  virtual bool vivo(int lado) const = 0;
  virtual int pontos(int lado) const = 0;
  virtual void desenhar(Quadro &q) const = 0;
  // Quem sobrou, ou -1 em empate e jogando sozinho.
  virtual int vencedor() const = 0;
  Sons sons;
};
