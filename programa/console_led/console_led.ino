// Console LED: ESP32-S3, matriz de 16 x 16 e o celular como controle.
//
// base.h, cobra.h, raquetes.h, mesa.h e tela.h são as regras, sem nada da placa.
// leds.cpp acende e toca, rede.cpp conversa com os celulares, pagina.h é o que eles veem.
// Pinos e rede ficam em config.h.
#include <Preferences.h>
#include "config.h"
#include "leds.h"
#include "mesa.h"
#include "rede.h"

static Mesa mesa;
static Preferences memoria;

static void jogar(void *) {
  static Quadro quadro;
  static uint8_t ponto[LEDS];
  uint32_t antes = millis(), avisou = 0, ajuste = 0;
  TickType_t volta = xTaskGetTickCount();
  Sons sons;
  Ajustes ajustes = mesa.ajustes;
  ordenar(ajustes.paineis, ponto);
  for (;;) {
    uint32_t agora = millis();
    travar();
    mesa.avancar(agora - antes);
    mesa.desenhar(quadro);
    sons = mesa.sons;
    mesa.sons.quantos = 0;
    if (mesa.mudouAjuste != ajuste) {
      ajuste = mesa.mudouAjuste;
      ajustes = mesa.ajustes;
      ordenar(ajustes.paineis, ponto);
    }
    if (agora - avisou >= 50) {
      avisou = agora;
      redeAvisar(quadro);
    }
    soltar();
    antes = agora;
    somTocar(sons, ajustes.som);
    ledsMostrar(quadro, ponto, ajustes);
    vTaskDelayUntil(&volta, pdMS_TO_TICKS(16));
  }
}

static void lerAjustes() {
  Ajustes a;
  memoria.begin("console-led");
  if (memoria.getBytes("ajustes1", &a, sizeof a) != sizeof a) return;
  uint8_t cantos = 0;
  for (Painel &p : a.paineis) {
    if (p.canto > 3 || p.giro > 3 || p.espelho > 1) return;
    cantos |= 1 << p.canto;
  }
  if (cantos == 15 && a.brilho >= 5 && a.brilho <= 100 && a.fonte >= 2 && a.fonte <= 5) mesa.ajustes = a;
}

void setup() {
  Serial.begin(115200);
  mesa.semear(esp_random());
  lerAjustes();
  somIniciar();
  if (!ledsIniciar()) Serial.println("Os LEDs não iniciaram: confira PINO_LEDS em config.h.");
  if (!redeIniciar(mesa)) {
    Serial.println("O Wi-Fi não subiu. Reiniciando.");
    delay(2000);
    ESP.restart();
  }
  xTaskCreatePinnedToCore(jogar, "mesa", 8192, nullptr, 5, nullptr, 1);
}

// Grava os ajustes depois que param de mudar, e nunca com uma partida andando: a gravação trava a placa por um instante.
void loop() {
  static uint32_t gravado = 0, visto = 0;
  delay(1500);
  travar();
  uint32_t agora = mesa.mudouAjuste;
  Ajustes a = mesa.ajustes;
  bool livre = mesa.fase == Mesa::ESPERA;
  soltar();
  if (agora != gravado && agora == visto && livre) {
    memoria.putBytes("ajustes1", &a, sizeof a);
    gravado = agora;
  }
  visto = agora;
}
