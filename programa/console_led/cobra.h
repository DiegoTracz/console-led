// Cobra, de um a quatro. Sozinho, joga até bater; em grupo, vence quem sobra.
#pragma once
#include "base.h"

class Cobra : public Jogo {
 public:
  struct Ponto {
    int8_t x, y;
    bool operator==(const Ponto &o) const { return x == o.x && y == o.y; }
  };
  struct Bicho {
    Ponto corpo[N * N + 1];                 // a cabeça é o primeiro
    int tamanho = 0;
    int dir = 0;
    int fila[2] = {0, 0}, naFila = 0;       // no máximo duas curvas guardadas, para o dedo rápido
    bool joga = false, viva = false;
    int pontos = 0;
    float morreuEm = 0;
  };

  void iniciar(uint8_t lados, uint8_t, uint32_t semente) override {
    static constexpr Ponto CABECA[4] = {{4, 3}, {12, 4}, {11, 12}, {3, 11}};
    static constexpr int DIRECAO[4] = {0, 3, 2, 1};
    sorteio.semear(semente);
    tempo = falta = 0;
    passos = quantos = comidas = 0;
    sons.quantos = 0;
    for (int l = 0; l < LADOS; l++) {
      Bicho &b = bichos[l];
      b = Bicho();
      if (!(lados >> l & 1)) continue;
      quantos++;
      b.joga = b.viva = true;
      b.dir = DIRECAO[l];
      b.tamanho = 3;
      for (int i = 0; i < 3; i++) b.corpo[i] = {int8_t(CABECA[l].x - DX[b.dir] * i), int8_t(CABECA[l].y - DY[b.dir] * i)};
    }
    for (int i = 0; i < (quantos > 2 ? 2 : 1); i++) porComida();
  }

  void virar(int lado, int direcao) override {
    Bicho &b = bichos[lado];
    if (!b.viva || b.naFila == 2) return;
    int ultima = b.naFila ? b.fila[b.naFila - 1] : b.dir;
    if (direcao == ultima || direcao == (ultima + 2) % 4) return;     // meia-volta não existe
    b.fila[b.naFila++] = direcao;
  }

  void sair(int lado) override {
    if (bichos[lado].viva) bater(bichos[lado]);
  }

  void avancar(float dt) override {
    tempo += dt;
    if (acabou()) return;
    falta += dt;
    while (falta >= intervalo() && !acabou()) {
      falta -= intervalo();
      passo();
    }
  }

  float intervalo() const {                                           // acelera devagar
    float s = .20f - .0006f * passos;
    return s < .11f ? .11f : s;
  }

  void passo() {
    Ponto nova[LADOS];
    bool andava[LADOS], comeu[LADOS], bateu[LADOS];
    passos++;
    for (int l = 0; l < LADOS; l++) {
      Bicho &b = bichos[l];
      andava[l] = b.viva;
      comeu[l] = bateu[l] = false;
      if (!b.viva) continue;
      if (b.naFila) {
        b.dir = b.fila[0];
        b.fila[0] = b.fila[1];
        b.naFila--;
      }
      nova[l] = {int8_t(b.corpo[0].x + DX[b.dir]), int8_t(b.corpo[0].y + DY[b.dir])};
      for (int c = 0; c < comidas; c++) comeu[l] = comeu[l] || nova[l] == comida[c];
      if (!comeu[l]) b.tamanho--;            // solta o rabo antes da conferência: dá para seguir a ponta de uma cobra
    }
    for (int l = 0; l < LADOS; l++) {
      if (!andava[l]) continue;
      bateu[l] = nova[l].x < 0 || nova[l].x >= N || nova[l].y < 0 || nova[l].y >= N || ocupado(nova[l]);
      for (int o = 0; o < LADOS; o++) bateu[l] = bateu[l] || (o != l && andava[o] && nova[o] == nova[l]);
    }
    for (int l = 0; l < LADOS; l++) {
      if (!andava[l]) continue;
      Bicho &b = bichos[l];
      if (bateu[l]) {
        bater(b);
        continue;
      }
      memmove(b.corpo + 1, b.corpo, b.tamanho * sizeof(Ponto));
      b.corpo[0] = nova[l];
      b.tamanho++;
    }
    for (int l = 0; l < LADOS; l++) {
      if (!comeu[l] || bateu[l]) continue;
      bichos[l].pontos++;
      for (int c = 0; c < comidas; c++) {
        if (nova[l] == comida[c]) {
          comida[c] = comida[--comidas];
          break;
        }
      }
      sons.por(880, 50);
      sons.por(1175, 60, 60);
      porComida();
    }
  }

  int vivas() const {
    int n = 0;
    for (const Bicho &b : bichos) n += b.viva;
    return n;
  }
  bool acabou() const override { return quantos == 1 ? vivas() == 0 : vivas() <= 1; }
  bool vivo(int lado) const override { return bichos[lado].viva; }
  int pontos(int lado) const override { return bichos[lado].pontos; }
  int vencedor() const override {
    if (quantos > 1 && vivas() == 1) {
      for (int l = 0; l < LADOS; l++) {
        if (bichos[l].viva) return l;
      }
    }
    return -1;
  }

  void desenhar(Quadro &q) const override {
    constexpr float APAGA = .9f;             // segundos que a cobra batida pisca antes de sumir
    q.limpar();
    for (int c = 0; c < comidas; c++) q.por(comida[c].x, comida[c].y, ROSA * (.7f + .3f * sinf(tempo * 14)));
    for (int l = 0; l < LADOS; l++) {
      const Bicho &b = bichos[l];
      float forca = 1;
      if (!b.joga) continue;
      if (!b.viva) {
        float passou = tempo - b.morreuEm;
        if (passou > APAGA || int(passou * 9) % 2) continue;
        forca = 1 - passou / APAGA;
      }
      for (int i = 0; i < b.tamanho; i++) {
        float f = .8f - .05f * i, claro = i ? 0 : .3f;
        Cor c = CORES[l] * (f < .25f ? .25f : f);
        q.por(b.corpo[i].x, b.corpo[i].y, Cor{c.r + claro, c.g + claro, c.b + claro} * forca);
      }
    }
  }

  Bicho bichos[LADOS];
  Ponto comida[2];
  int comidas = 0;

 private:
  bool ocupado(Ponto p) const {
    for (const Bicho &b : bichos) {
      for (int i = 0; b.viva && i < b.tamanho; i++) {
        if (b.corpo[i] == p) return true;
      }
    }
    return false;
  }
  void bater(Bicho &b) {
    b.viva = false;
    b.morreuEm = tempo;
    sons.por(150, 220);
  }
  // Longe da borda, onde não há cobra nem outra comida. Mesa cheia fica sem.
  void porComida() {
    Ponto livres[N * N];
    int n = 0;
    for (int8_t y = 1; y < N - 1; y++) {
      for (int8_t x = 1; x < N - 1; x++) {
        Ponto p{x, y};
        bool tem = ocupado(p);
        for (int c = 0; c < comidas; c++) tem = tem || comida[c] == p;
        if (!tem) livres[n++] = p;
      }
    }
    if (n) comida[comidas++] = livres[sorteio.ate(n)];
  }

  Sorteio sorteio;
  float tempo = 0, falta = 0;
  int passos = 0, quantos = 0;
};
