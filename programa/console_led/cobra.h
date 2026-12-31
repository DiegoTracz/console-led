// Cobra, de um a quatro. Sozinho, joga até bater; em grupo, vence quem sobra.
#pragma once
#include <stdlib.h>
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

  static constexpr int DISTRAI = 7;         // uma vez em tantos passos o robô não olha e segue reto

  void iniciar(uint8_t lados, uint8_t robos_, uint32_t semente) override {
    static constexpr Ponto CABECA[4] = {{4, 3}, {12, 4}, {11, 12}, {3, 11}};
    static constexpr int DIRECAO[4] = {0, 3, 2, 1};
    sorteio.semear(semente);
    tempo = falta = 0;
    passos = quantos = comidas = 0;
    robos = robos_;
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
      if (bichos[l].viva && robos >> l & 1) bichos[l].dir = pensar(l);
    }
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
  // O robô vai à comida mais perto por onde ainda caiba, longe da cabeça dos outros, e às vezes se distrai.
  int pensar(int l) {
    const Bicho &b = bichos[l];
    if (!sorteio.ate(DISTRAI)) return b.dir;
    bool cheio[N][N] = {};
    for (const Bicho &o : bichos) {                                   // a ponta do rabo sai do lugar neste passo
      for (int i = 0; o.viva && i < o.tamanho - 1; i++) cheio[o.corpo[i].y][o.corpo[i].x] = true;
    }
    int melhor = b.dir;
    long nota = -1;
    for (int curva = 0; curva < 4; curva++) {
      if (curva == 2) continue;                                       // meia-volta não existe
      int d = (b.dir + curva) % 4;
      Ponto p{int8_t(b.corpo[0].x + DX[d]), int8_t(b.corpo[0].y + DY[d])};
      if (!livre(cheio, p)) continue;
      int ate, casas = espaco(cheio, p, ate);
      bool perigo = false;
      for (int o = 0; o < LADOS; o++) {
        const Ponto &c = bichos[o].corpo[0];
        perigo = perigo || (o != l && bichos[o].viva && abs(c.x - p.x) + abs(c.y - p.y) == 1);
      }
      long n = (casas > b.tamanho ? 100000L : casas * 100L) + (perigo ? 0 : 50000L) + (N * N - ate);
      if (n > nota) nota = n, melhor = d;
    }
    return melhor;
  }
  static bool livre(const bool (&cheio)[N][N], Ponto p) {
    return p.x >= 0 && p.x < N && p.y >= 0 && p.y < N && !cheio[p.y][p.x];
  }
  // Quantas casas se alcançam a partir de p, e em quantos passos se chega à comida (N * N se não se chega).
  int espaco(const bool (&cheio)[N][N], Ponto p, int &ate) const {
    bool ido[N][N];
    memcpy(ido, cheio, sizeof ido);
    Ponto fila[N * N];
    int n = 0, fim = 0, longe = 0;
    ate = N * N;
    fila[n++] = p;
    ido[p.y][p.x] = true;
    for (int i = 0; i < n; longe++) {
      for (fim = n; i < fim; i++) {
        for (int c = 0; c < comidas; c++) {
          if (fila[i] == comida[c] && ate == N * N) ate = longe;
        }
        for (int d = 0; d < 4; d++) {
          Ponto v{int8_t(fila[i].x + DX[d]), int8_t(fila[i].y + DY[d])};
          if (!livre(ido, v)) continue;
          ido[v.y][v.x] = true;
          fila[n++] = v;
        }
      }
    }
    return n;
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
  uint8_t robos = 0;
};
