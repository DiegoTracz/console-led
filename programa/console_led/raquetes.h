// Raquetes, de duas a quatro: cada um defende a sua borda, e lado vazio vira parede.
#pragma once
#include "base.h"

class Raquetes : public Jogo {
 public:
  static constexpr int VIDAS = 3, TAMANHO = 4;
  static constexpr float MENOR = 1, MAIOR = N - 1 - TAMANHO;     // de onde a raquete começa: os cantos da mesa ficam livres
  static constexpr float PERTO = 1, LONGE = N - 2;               // entre onde a bola anda
  static constexpr float CORRE = 15, SEGURA = .13f;              // pontos por segundo com o dedo no botão; antes de SEGURA é um toque
  static constexpr float LANCA = 8.5f, TETO = 15, PAUSA = 1.4f;

  void iniciar(uint8_t lados, uint8_t robos_, uint32_t semente) override {
    sorteio.semear(semente);
    tempo = 0;
    robos = robos_;
    golDe = -1;
    sons.quantos = 0;
    for (int l = 0; l < LADOS; l++) {
      vidas[l] = lados >> l & 1 ? VIDAS : 0;
      raquete[l] = 6;
      indo[l] = 0;
    }
    centro();
  }

  void virar(int lado, int direcao) override {
    if (!vidas[lado]) return;
    int sentido = eixo(lado) ? DX[direcao] : DY[direcao];
    indo[lado] = sentido;                    // a direção que aponta para o centro ou para fora só para a raquete
    if (sentido) {
      desde[lado] = tempo;
      mover(lado, sentido);
    }
  }
  void soltar(int lado) override { indo[lado] = 0; }
  void sair(int lado) override {
    if (!vidas[lado]) return;
    vidas[lado] = 0;
    indo[lado] = 0;
    sons.por(150, 220);
  }

  void avancar(float dt) override {
    while (dt > 1e-6f && !acabou()) {
      float passo = dt < 1 / 60.f ? dt : 1 / 60.f;
      dt -= passo;
      tempo += passo;
      for (int l = 0; l < LADOS; l++) {
        if (vidas[l] && robos >> l & 1) robo(l);
        if (indo[l] && tempo - desde[l] > SEGURA) mover(l, indo[l] * CORRE * passo);
      }
      if (tempo >= saiEm) rolar(passo);
    }
    if (acabou()) tempo += dt;
  }

  int vivos() const {
    int n = 0;
    for (int v : vidas) n += v > 0;
    return n;
  }
  bool acabou() const override { return vivos() <= 1; }
  bool vivo(int lado) const override { return vidas[lado] > 0; }
  int pontos(int lado) const override { return vidas[lado]; }
  int vencedor() const override {
    for (int l = 0; l < LADOS; l++) {
      if (vidas[l] && vivos() == 1) return l;
    }
    return -1;
  }

  void desenhar(Quadro &q) const override {
    q.limpar();
    for (int l = 0; l < LADOS; l++) {
      if (vidas[l]) {
        for (int i = 0; i < TAMANHO; i++) q.porNaBorda(l, int(lroundf(raquete[l])) + i, CORES[l]);
      } else {
        for (int i = 1; i < N - 1; i++) q.porNaBorda(l, i, BRANCO * .15f);
      }
    }
    float passou = tempo - golEm;
    if (golDe >= 0 && passou < .7f && int(passou * 9) % 2 == 0) {
      for (int i = 1; i < N - 1; i++) q.porNaBorda(golDe, i, CORES[golDe] * .9f);
    }
    if (acabou()) return;
    if (tempo < saiEm) {
      for (int l = 0; l < LADOS; l++) {      // as vidas que restam, na frente de cada raquete
        for (int i = 0; i < vidas[l]; i++) q.porNaBorda(l, 5 + 2 * i, CORES[l] * .6f, 2);
      }
      if (int(tempo * 6) % 2) return;
    }
    q.por(lroundf(bola[0]), lroundf(bola[1]), BRANCO);
  }

  int vidas[LADOS] = {};
  float raquete[LADOS] = {};
  float bola[2] = {}, anda[2] = {};          // x e y

 private:
  static int eixo(int lado) { return lado % 2 ? 0 : 1; }                      // em que eixo a bola chega
  static float limite(int lado) { return lado == 1 || lado == 2 ? LONGE : PERTO; }
  static int fora(int lado) { return lado == 1 || lado == 2 ? 1 : -1; }

  void mover(int l, float quanto) {
    float v = raquete[l] + quanto;
    raquete[l] = v < MENOR ? MENOR : v > MAIOR ? MAIOR : v;
  }

  void centro() {
    int alvos[LADOS], n = 0;
    for (int l = 0; l < LADOS; l++) {
      if (vidas[l]) alvos[n++] = l;
    }
    bola[0] = bola[1] = 7.5f;
    saiEm = tempo + PAUSA;
    mirou = 0;
    if (!n) return;
    int alvo = alvos[sorteio.ate(n)];
    float abre = sorteio.entre(-.6f, .6f);
    anda[eixo(alvo)] = fora(alvo) * LANCA * cosf(abre);
    anda[1 - eixo(alvo)] = LANCA * sinf(abre);
  }

  void rolar(float dt) {
    bola[0] += anda[0] * dt;
    bola[1] += anda[1] * dt;
    for (int l = 0; l < LADOS; l++) {
      int e = eixo(l);
      if (anda[e] * fora(l) <= 0 || (bola[e] - limite(l)) * fora(l) < 0) continue;
      float onde = bola[1 - e] - raquete[l] - (TAMANHO - 1) / 2.f;            // 0 é o meio da raquete
      if (vidas[l] && fabsf(onde) > TAMANHO / 2.f + .3f) {
        levar(l);
        return;
      }
      bola[e] = limite(l);
      anda[e] = -anda[e];
      mirou = 0;
      if (vidas[l]) rebater(l, e, onde);
      else sons.por(330, 25);
    }
  }

  // Onde a bola pega na raquete muda o ângulo, e cada rebatida acelera.
  void rebater(int l, int e, float onde) {
    float ritmo = hypotf(anda[0], anda[1]) * 1.04f;
    if (ritmo > TETO) ritmo = TETO;
    float lateral = anda[1 - e] + onde * 2.2f + sorteio.entre(-.6f, .6f), mais = .8f * ritmo;   // nunca quase paralela à borda
    lateral = lateral > mais ? mais : lateral < -mais ? -mais : lateral;
    anda[1 - e] = lateral;
    anda[e] = copysignf(sqrtf(ritmo * ritmo - lateral * lateral), anda[e]);
    sons.por(700 + 60 * l, 35);
  }

  void levar(int l) {
    golDe = l;
    golEm = tempo;
    if (vidas[l] > 1) {
      vidas[l]--;
      sons.por(180, 300);
    } else {
      sair(l);
    }
    if (!acabou()) centro();
  }

  void robo(int l) {
    int e = eixo(l);
    float alvo = 7.5f;                       // a bola foi embora: volta ao meio
    if (anda[e] * fora(l) > 0 && tempo >= saiEm) {
      if (!(mirou >> l & 1)) {               // calcula uma vez onde ela chega, com um erro de gente
        mira[l] = chegada(l) + sorteio.entre(-1.9f, 1.9f) + sorteio.entre(-1.9f, 1.9f);
        mirou |= 1 << l;
      }
      alvo = mira[l];
    }
    float falta = alvo - (TAMANHO - 1) / 2.f - raquete[l];
    if (fabsf(falta) < .6f) indo[l] = 0;
    else if (indo[l] * falta <= 0) {
      indo[l] = falta > 0 ? 1 : -1;
      desde[l] = tempo;
    }
  }

  // Em que ponto da borda a bola chega, se as outras bordas a devolverem.
  float chegada(int l) const {
    int e = eixo(l);
    float largura = LONGE - PERTO;
    float onde = fmodf(bola[1 - e] + anda[1 - e] * (limite(l) - bola[e]) / anda[e] - PERTO, 2 * largura);
    if (onde < 0) onde += 2 * largura;
    return PERTO + (onde < 2 * largura - onde ? onde : 2 * largura - onde);
  }

  Sorteio sorteio;
  float tempo = 0, saiEm = 0, golEm = 0;
  float desde[LADOS] = {}, mira[LADOS] = {};
  int indo[LADOS] = {};
  int golDe = -1;
  uint8_t robos = 0, mirou = 0;
};
