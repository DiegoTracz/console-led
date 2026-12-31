// As regras, provadas no computador. Rodar: programa/testes/rodar.sh
#include <cstdio>
#include <cstring>
#include <memory>
#include <set>
#include <string>
#include "../console_led/mesa.h"

static int falhas = 0, feitas = 0;
#define CONFERE(x) (feitas++, (x) ? void() : (falhas++, void(printf("FALHOU %s:%d  %s\n", __func__, __LINE__, #x))))

static uint8_t mascara(std::initializer_list<int> lados) {
  uint8_t m = 0;
  for (int l : lados) m |= 1 << l;
  return m;
}
static void passar(Mesa &m, uint32_t ms, std::initializer_list<uint32_t> vivos = {}) {
  for (uint32_t t = 0; t < ms; t += 16) {
    if (t % 1600 == 0) {
      for (uint32_t q : vivos) m.mensagem(q, ".");
    }
    m.avancar(16);
    m.sons.quantos = 0;
  }
}
static std::unique_ptr<Mesa> nova() {
  auto m = std::make_unique<Mesa>();
  m->semear(7);
  return m;
}

// ---- cobra ----
static void cobraAndaCresceEBate() {
  Cobra c;
  c.iniciar(1, 0, 3);
  CONFERE(c.bichos[0].tamanho == 3 && c.comidas == 1);
  c.comida[0] = {4, 4};
  c.passo();
  CONFERE(c.pontos(0) == 1 && c.bichos[0].tamanho == 4 && c.comidas == 1);
  c.comida[0] = {1, 1};
  c.passo();
  CONFERE(c.bichos[0].tamanho == 4 && c.bichos[0].corpo[0] == (Cobra::Ponto{4, 5}));
  for (int i = 0; i < 20 && !c.acabou(); i++) c.passo();
  CONFERE(c.acabou() && !c.vivo(0) && c.vencedor() == -1);
}
static void cobraNaoDaMeiaVoltaEGuardaDuasCurvas() {
  Cobra c;
  c.iniciar(1, 0, 3);
  c.comida[0] = {1, 1};
  c.virar(0, 2);
  CONFERE(c.bichos[0].naFila == 0);
  c.virar(0, 1);
  c.virar(0, 3);
  CONFERE(c.bichos[0].naFila == 1);
  c.virar(0, 2);
  c.virar(0, 1);
  CONFERE(c.bichos[0].naFila == 2);
  c.passo();
  c.passo();
  CONFERE(c.vivo(0) && c.bichos[0].corpo[0] == (Cobra::Ponto{5, 2}));
}
static void cobraDeFrenteBatemAsDuas() {
  Cobra c;
  c.iniciar(mascara({0, 2}), 0, 3);
  for (int l : {0, 2}) {
    for (int i = 0; i < 3; i++) c.bichos[l].corpo[i] = {8, int8_t(l ? 9 + i : 7 - i)};
  }
  c.comida[0] = {1, 1};
  c.passo();
  CONFERE(c.acabou() && c.vencedor() == -1);
}
static void cobraSegueAPontaDoRabo() {
  Cobra c;
  c.iniciar(1, 0, 3);
  Cobra::Bicho &b = c.bichos[0];
  b.corpo[0] = {5, 5}, b.corpo[1] = {5, 6}, b.corpo[2] = {6, 6}, b.corpo[3] = {6, 5};
  b.tamanho = 4;
  b.dir = 2;
  c.comida[0] = {1, 1};
  c.virar(0, 1);
  c.passo();
  CONFERE(c.vivo(0));
}
static void cobraQueEncheAMesaNaoEstoura() {
  Cobra c;
  c.iniciar(1, 0, 3);
  Cobra::Bicho &b = c.bichos[0];
  b.tamanho = 0;                               // zigue-zague por tudo, menos [0][0]
  for (int y = 0; y < N; y++) {
    for (int x = 0; x < N; x++) b.corpo[N * N - 1 - (y * N + x)] = {int8_t(y % 2 ? N - 1 - x : x), int8_t(y)};
  }
  b.tamanho = N * N - 1;
  b.dir = 3;
  // a cabeça está na última linha; a única casa livre é o começo do zigue-zague
  c.comidas = 0;
  c.passo();
  CONFERE(b.tamanho <= N * N);
}

static void cobraRoboComeEUmDiaBate() {
  int comeu = 0, passos = 0, vezes = 0;
  for (uint32_t semente = 1; semente <= 200; semente++) {
    for (uint8_t lados : {mascara({0}), mascara({1, 3}), mascara({0, 1, 2, 3})}) {
      Cobra c;
      c.iniciar(lados, lados, semente);
      int n = 0;
      while (!c.acabou() && n++ < 20000) {
        c.passo();
        c.sons.quantos = 0;
      }
      CONFERE(c.acabou());
      if (lados == 1) comeu += c.pontos(0), passos += n, vezes++;
    }
  }
  printf("robô sozinho na Cobra: come %.1f e dura %d passos, em média\n", comeu / float(vezes), passos / vezes);
  CONFERE(comeu >= 6 * vezes && comeu <= 40 * vezes);
}
static void cobraRoboFogeDaParedeEDaCabecaDoOutro() {
  int vivas = 0;
  for (uint32_t semente = 1; semente <= 200; semente++) {
    Cobra c;
    c.iniciar(1, 1, semente);
    for (int i = 0; i < 3; i++) c.bichos[0].corpo[i] = {int8_t(15 - i), 0};     // no canto, de cara para a parede
    c.bichos[0].dir = 1;
    c.passo();
    vivas += c.vivo(0);
    CONFERE(!c.vivo(0) || c.bichos[0].corpo[0] == (Cobra::Ponto{15, 1}));
  }
  CONFERE(vivas > 150 && vivas < 200);                         // quase sempre: ele se distrai
}

// ---- raquetes ----
static void raquetesTerminamEComVencedor() {
  for (uint32_t semente = 1; semente < 40; semente++) {
    for (uint8_t lados : {mascara({0, 2}), mascara({3, 0}), mascara({0, 1, 2, 3})}) {
      Raquetes r;
      r.iniciar(lados, lados, semente);
      int voltas = 0;
      Quadro q;
      while (!r.acabou() && voltas++ < 60 * 60 * 20) {
        r.avancar(1 / 60.f);
        r.sons.quantos = 0;
        CONFERE(r.bola[0] > -1 && r.bola[0] < N && r.bola[1] > -1 && r.bola[1] < N);
        if (voltas % 50 == 0) r.desenhar(q);
        if (falhas) return;
      }
      CONFERE(r.acabou() && r.vencedor() >= 0 && lados >> r.vencedor() & 1);
    }
  }
}
static void raqueteAndaUmPontoNoToqueECorreSeSegura() {
  Raquetes r;
  r.iniciar(mascara({0, 2}), 0, 1);
  r.virar(0, 1);
  CONFERE(r.raquete[0] == 7);
  r.avancar(.1f);
  CONFERE(r.raquete[0] == 7);
  r.avancar(2);
  CONFERE(r.raquete[0] == Raquetes::MAIOR);
  r.soltar(0);
  r.virar(0, 0);
  CONFERE(r.raquete[0] == Raquetes::MAIOR);
}

// ---- mesa ----
static void cimaApontaParaOCentroDeQualquerLado() {
  for (int lado = 0; lado < 4; lado++) {
    auto m = nova();
    char t[3] = {'l', char('0' + lado), 0};
    CONFERE(m->mensagem(9, t) && m->mensagem(9, "i"));
    passar(*m, 3050, {9});
    CONFERE(m->fase == Mesa::JOGANDO);
    CONFERE(m->cobra.bichos[lado].dir == (4 - lado) % 4);       // a cobra nasce indo para o centro, que é o "cima" de quem joga
    m->mensagem(9, "d1");
    CONFERE(m->cobra.bichos[lado].fila[0] == (5 - lado) % 4);
  }
}
static void oLugarEDeQuemSentouPrimeiro() {
  auto m = nova();
  CONFERE(m->mensagem(1, "l0") && !m->mensagem(2, "l0") && m->ladoDe(2) == -1);
  CONFERE(m->mensagem(1, "l3") && m->ladoDe(1) == 3 && m->mensagem(2, "l0"));
  CONFERE(m->mensagem(1, "x") && m->ladoDe(1) == -1);
  CONFERE(!m->mensagem(0, "l1"));
}
static void quemNaoSentouNaoMandaNaPartida() {
  auto m = nova();
  CONFERE(!m->mensagem(5, "i") && !m->mensagem(5, "d1") && !m->mensagem(5, "s"));
  m->mensagem(1, "l0");
  m->mensagem(1, "i");
  CONFERE(!m->mensagem(5, "p") && !m->mensagem(5, "l1") && !m->mensagem(5, "b50") && !m->mensagem(5, "j1") && !m->mensagem(5, "t1"));
}
static void sozinhoNasRaquetesGanhaUmRoboEmFrente() {
  auto m = nova();
  m->mensagem(1, "l1");
  m->mensagem(1, "j1");
  m->mensagem(1, "i");
  CONFERE(m->robos == 1 << 3 && m->naPartida == mascara({1, 3}));
  passar(*m, 60000 * 3, {1});
  CONFERE(m->fase == Mesa::ESPERA && m->venceu >= 0);
}
static void alguemPoeETiraRobos() {
  auto m = nova();
  char t[400];
  CONFERE(!m->mensagem(1, "r2"));                               // de pé não se mexe na mesa
  m->mensagem(1, "l0");
  CONFERE(!m->mensagem(1, "r0") && !m->mensagem(1, "r4") && !m->mensagem(1, "r") && !m->convidados);
  CONFERE(m->mensagem(1, "r2") && m->mensagem(1, "r1") && m->convidados == mascara({1, 2}));
  CONFERE(m->mensagem(1, "r1") && m->convidados == mascara({2}));
  m->estado(1, t, sizeof t);
  CONFERE(strstr(t, "\"lados\":[[1,0,0,0],[0,0,0,0],[2,0,0,0],[0,0,0,0]]"));
  Quadro q;
  m->desenhar(q);
  CONFERE(q.p[15][5].g > .3f && q.p[15][5].g < .4f && q.p[0][5].b > .3f && q.p[5][15].r == 0);      // a borda do robô também acende
  CONFERE(m->mensagem(2, "l2") && !m->convidados && !m->mensagem(1, "r2"));   // a pessoa fica com o lugar dele
  m->mensagem(2, "x");
  m->mensagem(1, "r3");
  m->mensagem(1, "x");
  CONFERE(!m->convidados);
}
static void contraRobosNosDoisJogos() {
  for (const char *jogo : {"j0", "j1"}) {
    auto m = nova();
    m->mensagem(1, "l1");
    m->mensagem(1, jogo);
    m->mensagem(1, "r0");
    m->mensagem(1, "r2");
    m->mensagem(1, "i");
    CONFERE(m->robos == mascara({0, 2}) && m->naPartida == mascara({0, 1, 2}) && !m->mensagem(1, "r3"));
    passar(*m, 60000 * 5, {1});
    CONFERE(m->fase == Mesa::ESPERA && m->convidados == mascara({0, 2}) && m->venceu != 1);
    CONFERE(m->mensagem(1, "i") && m->robos == mascara({0, 2}));             // continuam para a revanche
    m->mensagem(1, "x");
    CONFERE(m->fase == Mesa::ESPERA && !m->convidados && !m->naPartida);
  }
}
static void quemSentaNoLugarDoRoboNaoHerdaOsPontos() {
  auto m = nova();
  m->mensagem(1, "l0");
  m->mensagem(1, "j1");
  m->mensagem(1, "i");
  passar(*m, 60000 * 3, {1});
  CONFERE(m->fase == Mesa::ESPERA && m->robos == mascara({2}));
  m->mensagem(2, "l2");
  CONFERE(!m->robos && m->venceu == -1);
}
static void paradaAMesaMostraOJogoEscolhido() {
  auto m = nova();
  m->mensagem(1, "l0");
  for (const char *jogo : {"j1", "j0"}) {
    m->mensagem(1, jogo);
    std::set<std::string> quadros;
    char t[400];
    for (int i = 0; i < 60 * 180; i++) {                        // três minutos: mais de uma partida de mostra
      if (i % 100 == 0) m->mensagem(1, ".");
      m->avancar(16);
      CONFERE(!m->sons.quantos && m->fase == Mesa::ESPERA);
      if (i % 60) continue;
      Quadro q;
      m->desenhar(q);
      quadros.insert(std::string(reinterpret_cast<char *>(&q), sizeof q));
    }
    m->estado(1, t, sizeof t);
    CONFERE(quadros.size() > 100 && strstr(t, "\"venceu\":-1,\"lados\":[[1,0,0,0],[0,0,0,0],[0,0,0,0],[0,0,0,0]]"));
  }
  m->mensagem(1, "i");                                          // a partida de verdade começa do zero
  passar(*m, 3050, {1});
  CONFERE(m->fase == Mesa::JOGANDO && m->cobra.vivas() == 1 && m->cobra.pontos(0) == 0);
}
static void celularQueSomeSaiEAPartidaAcaba() {
  auto m = nova();
  m->mensagem(1, "l0");
  m->mensagem(2, "l2");
  m->mensagem(1, "j1");
  m->mensagem(1, "i");
  passar(*m, 3100, {1, 2});
  passar(*m, 8200, {1});
  CONFERE(m->ladoDe(2) == -1 && m->fase == Mesa::FIM && m->venceu == 0);
}
static void semNinguemOJogoVoltaAEspera() {
  auto m = nova();
  m->mensagem(1, "l0");
  m->mensagem(1, "j1");
  m->mensagem(1, "i");
  passar(*m, 3100, {1});
  passar(*m, 9000);
  CONFERE(m->fase == Mesa::ESPERA && m->ladoDe(1) == -1 && !m->naPartida);
  m->mensagem(1, "l0");
  m->mensagem(1, "i");
  m->mensagem(1, "x");
  CONFERE(m->fase == Mesa::ESPERA);
}
static void mensagemTortaNaoFazNada() {
  auto m = nova();
  m->mensagem(1, "l0");
  Ajustes antes = m->ajustes;
  for (const char *t : {"", "l", "l4", "l-1", "l00000000001", "r", "r0", "r4", "r1x", "z", "b4", "b101", "b5x", "f1", "f6", "m", "m0", "m012", "m4000", "m0400", "m0040", "m0002", "m00000", "d9", "j2", "n2", "t9", ".x"}) CONFERE(!m->mensagem(1, t));
  CONFERE(!memcmp(&antes, &m->ajustes, sizeof antes) && !m->mudouAjuste);
}
static void duasMatrizesNaoFicamNoMesmoCanto() {
  auto m = nova();
  CONFERE(m->mensagem(1, "m0321") && m->ajustes.paineis[0].canto == 3 && m->ajustes.paineis[3].canto == 0 && m->ajustes.paineis[0].giro == 2 && m->ajustes.paineis[0].espelho == 1);
}
static void oEstadoCabeEEJson() {
  auto m = nova();
  char t[400];
  const uint32_t gente[4] = {0xffffffff, 2, 3, 4};
  for (int l = 0; l < 4; l++) {
    char c[3] = {'l', char('0' + l), 0};
    m->mensagem(gente[l], c);
  }
  m->mensagem(2, "b100");
  m->mensagem(2, "i");
  passar(*m, 3100, {gente[0], 2, 3, 4});
  int n = m->estado(3, t, sizeof t);
  CONFERE(n > 0 && n < 330 && t[n - 1] == '}' && strstr(t, "\"eu\":2") && strstr(t, "\"fase\":2"));
  CONFERE(m->estado(3, t, 60) == 0);
}
static void todaTelaDesenhaSemSairDaMesa() {
  auto m = nova();
  Quadro q;
  m->mensagem(1, "t1");
  m->desenhar(q);
  CONFERE(q.p[15][0].b == 1 && q.p[15][8].r == 1);              // o 1 no alto à esquerda, o 2 à direita
  for (const char *jogo : {"j0", "j1"}) {
    m->mensagem(1, "l0");
    m->mensagem(2, "l1");
    m->mensagem(1, jogo);
    m->mensagem(1, "i");
    for (int i = 0; i < 6000; i++) {
      if (i % 90 == 0) m->mensagem(1, "."), m->mensagem(2, ".");
      if (i % 37 == 0) m->mensagem(1, i % 2 ? "d1" : "d0");
      m->avancar(16);
      m->sons.quantos = 0;
      m->desenhar(q);
    }
  }
}

// ---- tela ----
static void cadaPontoTemUmLed() {
  for (int giro = 0; giro < 4; giro++) {
    for (int espelho = 0; espelho < 2; espelho++) {
      Painel p[4];
      for (int i = 0; i < 4; i++) p[i] = {uint8_t(3 - i), uint8_t(giro), uint8_t(espelho)};
      uint8_t ponto[LEDS];
      ordenar(p, ponto);
      CONFERE(std::set<int>(ponto, ponto + LEDS).size() == LEDS);
    }
  }
  Ajustes a;
  uint8_t ponto[LEDS];
  ordenar(a.paineis, ponto);
  auto em = [](int x, int y) { return y * N + x; };
  CONFERE(ponto[0] == em(7, 15) && ponto[7] == em(0, 15) && ponto[8] == em(0, 14) && ponto[64] == em(15, 15) && ponto[128] == em(7, 7));
  a.paineis[0].giro = 1;                                        // um quarto de volta no sentido do relógio: o primeiro LED desce
  ordenar(a.paineis, ponto);
  CONFERE(ponto[0] == em(7, 8) && ponto[7] == em(7, 15));
}
static void oBrancoTotalNaoPassaDaFonte() {
  Quadro q;
  for (auto &linha : q.p) {
    for (Cor &c : linha) c = BRANCO;
  }
  Ajustes a;
  uint8_t ponto[LEDS], grb[LEDS * 3];
  ordenar(a.paineis, ponto);
  a.brilho = 100;
  for (int fonte = 2; fonte <= 5; fonte++) {
    a.fonte = fonte;
    acender(q, ponto, a, grb);
    float ma = 500 + LEDS;
    for (uint8_t v : grb) ma += v / 255.f * 20;
    CONFERE(ma <= fonte * 1000 && ma > fonte * 1000 * .8f);
  }
}
static void corFracaNaoApagaNoBrilhoMinimo() {
  Quadro q;
  q.por(0, 0, CORES[0] * .25f);
  Ajustes a;
  a.brilho = 5;
  uint8_t ponto[LEDS], grb[LEDS * 3];
  ordenar(a.paineis, ponto);
  acender(q, ponto, a, grb);
  int acesos = 0;
  for (uint8_t v : grb) acesos += v > 0;
  CONFERE(acesos > 0 && acesos <= 3);
}
static void osBitsSaemNoFormatoDaFita() {
  uint8_t grb[LEDS * 3] = {0xA5}, saida[PULSOS];
  pulsar(grb, saida);
  // 1 0 1 0 0 1 0 1 -> 110 100 110 100 100 110 100 110
  CONFERE(saida[0] == 0 && saida[1] == 0xD3 && saida[2] == 0x49 && saida[3] == 0xA6);
  CONFERE(saida[4] == 0x92 && saida[PULSOS - SILENCIO] == 0 && saida[PULSOS - 1] == 0);
}

int main() {
  cobraAndaCresceEBate();
  cobraNaoDaMeiaVoltaEGuardaDuasCurvas();
  cobraDeFrenteBatemAsDuas();
  cobraSegueAPontaDoRabo();
  cobraQueEncheAMesaNaoEstoura();
  cobraRoboComeEUmDiaBate();
  cobraRoboFogeDaParedeEDaCabecaDoOutro();
  raquetesTerminamEComVencedor();
  raqueteAndaUmPontoNoToqueECorreSeSegura();
  cimaApontaParaOCentroDeQualquerLado();
  oLugarEDeQuemSentouPrimeiro();
  quemNaoSentouNaoMandaNaPartida();
  sozinhoNasRaquetesGanhaUmRoboEmFrente();
  alguemPoeETiraRobos();
  contraRobosNosDoisJogos();
  quemSentaNoLugarDoRoboNaoHerdaOsPontos();
  paradaAMesaMostraOJogoEscolhido();
  celularQueSomeSaiEAPartidaAcaba();
  semNinguemOJogoVoltaAEspera();
  mensagemTortaNaoFazNada();
  duasMatrizesNaoFicamNoMesmoCanto();
  oEstadoCabeEEJson();
  todaTelaDesenhaSemSairDaMesa();
  cadaPontoTemUmLed();
  oBrancoTotalNaoPassaDaFonte();
  corFracaNaoApagaNoBrilhoMinimo();
  osBitsSaemNoFormatoDaFita();
  printf("%d conferências, %d falhas\n", feitas, falhas);
  return falhas > 0;
}
