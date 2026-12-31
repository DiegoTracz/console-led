// A mesa: quem está em cada lado, a vez de cada tela e as mensagens dos celulares.
//
// O celular manda texto curto, e quem o identifica é um número que ele sorteia e guarda:
//   .        estou aqui (a cada 2 s)          l0 a l3  sentar num lado         x        sair do lugar
//   d0 a d3  apertou uma direção              s        soltou                  j0, j1   escolher o jogo
//   i        começar                          p        parar             r0 a r3  pôr ou tirar um robô do lado
//   b5-b100  brilho      f2-f5  fonte em A    n0, n1   som    t0, t1  imagem de teste
//   mPCGE    matriz P no canto C, giro G, espelho E
// A resposta é o JSON de estado().
#pragma once
#include <stdio.h>
#include <stdlib.h>
#include "cobra.h"
#include "raquetes.h"
#include "tela.h"

class Mesa {
 public:
  enum Fase { ESPERA, CONTAGEM, JOGANDO, FIM };
  static constexpr uint32_t SUMIU = 8000;              // ms sem notícia: o celular caiu ou apagou a tela
  static constexpr uint32_t TESTE = 180000;            // a imagem de teste não fica acesa para sempre
  static constexpr float PAUSA = 1.5f;                 // segundos entre uma partida de mostra e a outra
  static constexpr float CENA = .8f, FESTA = 5;        // segundos da última cena e até voltar à espera

  void semear(uint32_t semente) { sorteio.semear(semente); }

  // Devolve se entendeu.
  bool mensagem(uint32_t quem, const char *t) {
    if (!quem) return false;
    int lado = ladoDe(quem);
    if (lado >= 0) visto[lado] = agora;
    bool parada = fase == ESPERA || fase == FIM;
    int v = t[0] && t[1] ? numero(t + 1) : -1;
    switch (t[0]) {
      case '.': return !t[1];
      case 'l':
        if (v < 0 || v >= LADOS || !parada || (cadeira[v] && cadeira[v] != quem)) return false;
        if (lado >= 0) cadeira[lado] = 0;
        cadeira[v] = quem;
        visto[v] = agora;
        convidados &= ~(1 << v);                       // a pessoa fica com o lugar do robô
        if (robos >> v & 1) limparResultado();         // e os pontos dele não são dela
        return true;
      case 'r':
        if (lado < 0 || v < 0 || v >= LADOS || !parada || cadeira[v]) return false;
        convidados ^= 1 << v;
        mudar(ESPERA);
        limparResultado();
        return true;
      case 'x':
        if (lado < 0) return false;
        largar(lado);
        return true;
      case 'd':
        if (lado < 0 || v < 0 || v > 3 || fase != JOGANDO) return false;
        jogo().virar(lado, (v - lado + 4) % 4);       // "cima" aponta para o centro, de onde a pessoa está
        return true;
      case 's':
        if (lado < 0) return false;
        if (fase == JOGANDO) jogo().soltar(lado);
        return true;
      case 'j':
        if (v < 0 || v > 1 || !parada) return false;
        if (v != escolhido) {                          // a última cena e os pontos eram do outro jogo
          mudar(ESPERA);
          limparResultado();
          mostra = false;
        }
        escolhido = v;
        return true;
      case 'i':
        if (lado < 0 || !parada) return false;
        comecar();
        return true;
      case 'p':
        if (lado < 0 || parada) return false;
        mudar(ESPERA);
        limparResultado();
        return true;
    }
    return parada && ajustar(t, v);
  }

  // A conexão caiu: a raquete não pode seguir andando sozinha. O lugar espera o SUMIU.
  void desligou(uint32_t quem) {
    int lado = ladoDe(quem);
    if (lado >= 0 && fase == JOGANDO) jogo().soltar(lado);
  }

  void avancar(uint32_t ms) {
    agora += ms;
    float dt = ms / 1000.f;
    naFase += dt;
    for (int l = 0; l < LADOS; l++) {
      if (cadeira[l] && agora - visto[l] > SUMIU) largar(l);
    }
    if (teste && agora - testeEm > TESTE) teste = false;
    if (fase == ESPERA) {                              // parada, a mesa mostra os robôs jogando o jogo escolhido
      if (!mostra || acabouHa > PAUSA) {
        jogo().iniciar(15, 15, sorteio.proximo());
        mostra = true;
        acabouHa = 0;
      }
      jogo().avancar(dt);
      jogo().sons.quantos = 0;                         // em silêncio
      if (jogo().acabou()) acabouHa += dt;
    } else if (fase == CONTAGEM) {
      int n = 3 - int(naFase);
      if (n != contou && n > 0) sons.por(520, 90);
      contou = n;
      if (naFase >= 3) {
        jogo().iniciar(naPartida, robos, sorteio.proximo());
        sons.por(1040, 220);
        mudar(JOGANDO);
      }
    } else if (fase == JOGANDO) {
      jogo().avancar(dt);
      recolher();
      if (jogo().acabou()) {
        venceu = jogo().vencedor();
        for (int l = 0; l < LADOS; l++) pontos[l] = jogo().pontos(l);
        static constexpr uint16_t NOTAS[4] = {523, 659, 784, 1047};
        for (int i = 0; venceu >= 0 && i < 4; i++) sons.por(NOTAS[i], i == 3 ? 320 : 110, 500 + 120 * i);
        mudar(FIM);
      }
    } else if (fase == FIM) {
      jogo().avancar(dt);
      jogo().sons.quantos = 0;
      if (naFase > CENA + FESTA) mudar(ESPERA);
    }
  }

  void desenhar(Quadro &q) const {
    if (teste && fase == ESPERA) return imagemDeTeste(q);
    if (fase == JOGANDO || (fase == FIM && (naFase < CENA || venceu < 0))) return jogo().desenhar(q);
    q.limpar();
    if (fase == FIM) {                                 // a cor de quem venceu enche a mesa a partir da borda
      for (int fundo = 0; fundo < N && fundo < (naFase - CENA) * 24; fundo++) {
        float f = .55f + .35f * sinf(naFase * 6 - fundo * .7f);
        for (int i = 0; i < N; i++) q.porNaBorda(venceu, i, CORES[venceu] * f, fundo);
      }
      return;
    }
    if (fase == CONTAGEM) {
      int lado = 0;
      while (lado < 3 && !cadeira[lado]) lado++;
      algarismo(q, 3 - int(naFase), lado, 5, 3, 2, BRANCO * (1 - .6f * (naFase - int(naFase))));
    } else if (mostra) {
      jogo().desenhar(q);
    }
    for (int l = 0; l < LADOS; l++) {                  // quem já sentou vê a sua borda acesa
      if (!cadeira[l] && !((fase == CONTAGEM ? naPartida : convidados) >> l & 1)) continue;
      for (int i = 1; i < N - 1; i++) {
        if (fase == CONTAGEM) q.porNaBorda(l, i, CORES[l]);
        else if (apagado(q.naBorda(l, i))) q.porNaBorda(l, i, CORES[l] * .35f);    // por trás do jogo que ela mostra
      }
    }
  }

  // Cada lado é [quem está: 1 pessoa, 2 robô; na partida: 1 pessoa, 2 robô; vivo; pontos]. Devolve o tamanho, ou 0 se não coube.
  int estado(uint32_t quem, char *saida, int cabe) const {
    int n = snprintf(saida, cabe, "{\"fase\":%d,\"jogo\":%d,\"eu\":%d,\"venceu\":%d,\"lados\":[", fase, escolhido, ladoDe(quem), venceu);
    for (int l = 0; l < LADOS && n < cabe; l++) {
      bool joga = naPartida >> l & 1, robo = robos >> l & 1;
      int p = fase == JOGANDO ? jogo().pontos(l) : pontos[l];
      n += snprintf(saida + n, cabe - n, "%s[%d,%d,%d,%d]", l ? "," : "", cadeira[l] ? 1 : convidados >> l & 1 ? 2 : 0, joga ? robo ? 2 : 1 : 0,
                    fase == JOGANDO ? jogo().vivo(l) : 0, joga && fase != CONTAGEM ? p : 0);
    }
    if (n < cabe) n += snprintf(saida + n, cabe - n, "],\"ajustes\":{\"brilho\":%d,\"fonte\":%d,\"som\":%d,\"teste\":%d,\"paineis\":[", ajustes.brilho, ajustes.fonte, ajustes.som, teste);
    for (int i = 0; i < PAINEIS && n < cabe; i++) {
      const Painel &p = ajustes.paineis[i];
      n += snprintf(saida + n, cabe - n, "%s[%d,%d,%d]", i ? "," : "", p.canto, p.giro, p.espelho);
    }
    if (n < cabe) n += snprintf(saida + n, cabe - n, "]}}");
    return n < cabe ? n : 0;
  }

  int ladoDe(uint32_t quem) const {
    for (int l = 0; l < LADOS; l++) {
      if (quem && cadeira[l] == quem) return l;
    }
    return -1;
  }

  Ajustes ajustes;
  uint32_t mudouAjuste = 0;                            // sobe a cada ajuste, para quem grava saber
  Fase fase = ESPERA;
  bool teste = false;
  int escolhido = 0, venceu = -1;
  int pontos[LADOS] = {};
  uint8_t naPartida = 0, robos = 0;                    // da partida, ou da última
  uint8_t convidados = 0;                              // os robôs que alguém pôs na mesa: ficam de uma partida para a outra
  Sons sons;
  Cobra cobra;
  Raquetes raquetes;

 private:
  // Só algarismos, até três; qualquer outra coisa é -1.
  static int numero(const char *t) {
    int v = 0, n = 0;
    for (; *t; t++, n++) {
      if (*t < '0' || *t > '9' || n == 3) return -1;
      v = v * 10 + *t - '0';
    }
    return n ? v : -1;
  }

  bool ajustar(const char *t, int v) {
    switch (t[0]) {
      case 'b':
        if (v < 5 || v > 100) return false;
        ajustes.brilho = v;
        break;
      case 'f':
        if (v < 2 || v > 5) return false;
        ajustes.fonte = v;
        break;
      case 'n':
        if (v < 0 || v > 1) return false;
        ajustes.som = v;
        break;
      case 't':
        if (v < 0 || v > 1) return false;
        teste = v;
        testeEm = agora;
        if (fase == FIM) mudar(ESPERA);
        return true;
      case 'm': {
        static constexpr char MAIOR[5] = "3331";
        for (int i = 0; i < 4; i++) {
          if (t[1 + i] < '0' || t[1 + i] > MAIOR[i]) return false;
        }
        if (t[5]) return false;
        Painel &p = ajustes.paineis[t[1] - '0'];
        uint8_t canto = t[2] - '0';
        for (Painel &o : ajustes.paineis) {            // duas matrizes não ficam no mesmo canto: elas trocam
          if (&o != &p && o.canto == canto) o.canto = p.canto;
        }
        p = {canto, uint8_t(t[3] - '0'), uint8_t(t[4] - '0')};
        testeEm = agora;
        break;
      }
      default: return false;
    }
    mudouAjuste++;
    return true;
  }

  Jogo &jogo() { return escolhido ? static_cast<Jogo &>(raquetes) : cobra; }
  const Jogo &jogo() const { return escolhido ? static_cast<const Jogo &>(raquetes) : cobra; }

  static bool apagado(Cor c) { return c.r < .2f && c.g < .2f && c.b < .2f; }

  void mudar(Fase f) {
    if (fase != f) mostra = false;
    fase = f;
    naFase = 0;
  }
  void limparResultado() {
    venceu = -1;
    naPartida = robos = 0;
    memset(pontos, 0, sizeof pontos);
  }
  void comecar() {
    int gente = 0, um = 0;
    limparResultado();
    teste = false;
    for (int l = 0; l < LADOS; l++) {
      if (!cadeira[l]) continue;
      naPartida |= 1 << l;
      um = l;
      gente++;
    }
    robos = convidados;
    if (escolhido == 1 && gente == 1 && !robos) robos = 1 << (um + 2) % 4;      // raquetes pede dois: um robô senta em frente
    naPartida |= robos;
    contou = 0;
    mudar(CONTAGEM);
  }
  void largar(int lado) {
    cadeira[lado] = 0;
    if (fase == JOGANDO && naPartida >> lado & 1) jogo().sair(lado);
    if (fase == CONTAGEM) {
      naPartida &= ~(1 << lado);
      if (!(naPartida & ~robos)) {
        mudar(ESPERA);
        limparResultado();
      }
    }
    bool alguem = false, sentado = false;
    for (int l = 0; l < LADOS; l++) {
      sentado = sentado || cadeira[l];
      alguem = alguem || (cadeira[l] && naPartida >> l & 1);
    }
    if (!sentado) convidados = 0;                      // os robôs saem com a última pessoa
    if (fase == JOGANDO && !alguem) {                  // robô não joga sozinho
      mudar(ESPERA);
      limparResultado();
    }
  }
  void recolher() {
    for (int i = 0; i < jogo().sons.quantos; i++) sons.por(jogo().sons.fila[i].hz, jogo().sons.fila[i].ms, jogo().sons.fila[i].atraso);
    jogo().sons.quantos = 0;
  }

  static void algarismo(Quadro &q, int n, int lado, int coluna, int linha, int passo, Cor c) {
    static const char *FORMA[4] = {"010110010010111", "111001111100111", "111001011001111", "101101111001001"};
    if (n < 1 || n > 4) return;
    for (int i = 0; i < 15; i++) {
      if (FORMA[n - 1][i] == '0') continue;
      for (int k = 0; k < passo * passo; k++) q.porVirado(lado, coluna + i % 3 * passo + k % passo, linha + i / 3 * passo + k / passo, c);
    }
  }
  // Montagem certa é ler 1 2 em cima e 3 4 embaixo, em pé, com o ponto colorido no alto à esquerda de cada um.
  static void imagemDeTeste(Quadro &q) {
    q.limpar();
    for (int c = 0; c < PAINEIS; c++) {
      int x = c % 2 * LED, y = c / 2 * LED;
      for (int i = 0; i < LED * LED; i++) q.porVirado(0, x + i % LED, y + i / LED, CORES[c] * .3f);
      algarismo(q, c + 1, 0, x + 3, y + 2, 1, BRANCO * .8f);
      q.porVirado(0, x, y, CORES[c]);
    }
  }

  uint32_t cadeira[LADOS] = {}, visto[LADOS] = {};
  uint32_t agora = 0, testeEm = 0;
  float naFase = 0, acabouHa = 0;
  bool mostra = false;
  int contou = 0;
  Sorteio sorteio;
};
