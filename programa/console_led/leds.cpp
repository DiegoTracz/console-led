// Os LEDs saem pelo SPI com DMA: o Wi-Fi não atrapalha o tempo de cada bit, e não precisa de biblioteca.
#include "leds.h"
#include <Arduino.h>
#include <driver/spi_master.h>
#include <esp_heap_caps.h>
#include "config.h"

static spi_device_handle_t fita;
static uint8_t *pulsos;

bool ledsIniciar() {
  pulsos = static_cast<uint8_t *>(heap_caps_calloc(1, PULSOS, MALLOC_CAP_DMA));
  spi_bus_config_t fios = {};
  fios.mosi_io_num = PINO_LEDS;
  fios.miso_io_num = fios.sclk_io_num = fios.quadwp_io_num = fios.quadhd_io_num = -1;
  fios.max_transfer_sz = PULSOS;
  spi_device_interface_config_t modo = {};
  modo.clock_speed_hz = 2500000;
  modo.spics_io_num = -1;
  modo.queue_size = 1;
  return pulsos && spi_bus_initialize(SPI2_HOST, &fios, SPI_DMA_CH_AUTO) == ESP_OK && spi_bus_add_device(SPI2_HOST, &modo, &fita) == ESP_OK;
}

void ledsMostrar(const Quadro &q, const uint8_t *ponto, const Ajustes &a) {
  static uint8_t grb[LEDS * 3];
  acender(q, ponto, a, grb);
  pulsar(grb, pulsos);
  spi_transaction_t envio = {};
  envio.length = PULSOS * 8;
  envio.tx_buffer = pulsos;
  spi_device_transmit(fita, &envio);
}

#if PINO_BUZZER >= 0
static bool tocando;

static void calar() {
  if (tocando) ledcDetach(PINO_BUZZER);
  tocando = false;
  pinMode(PINO_BUZZER, OUTPUT);
  digitalWrite(PINO_BUZZER, BUZZER_ATIVO_BAIXO ? HIGH : LOW);
}

void somIniciar() { calar(); }

void somTocar(Sons &novos, bool ligado) {
  struct Marcado {
    uint32_t comeca;
    uint16_t hz, ms;
  };
  static Marcado agenda[12];
  static int marcados;
  static uint32_t acaba;
  uint32_t agora = millis();
  for (int i = 0; i < novos.quantos && marcados < 12; i++) agenda[marcados++] = {agora + novos.fila[i].atraso, novos.fila[i].hz, novos.fila[i].ms};
  novos.quantos = 0;
  for (int i = 0; i < marcados;) {
    if (int32_t(agora - agenda[i].comeca) < 0) {
      i++;
      continue;
    }
    if (ligado) {
      if (tocando) ledcDetach(PINO_BUZZER);
      tocando = ledcAttach(PINO_BUZZER, agenda[i].hz, 10) && ledcWrite(PINO_BUZZER, 512);
      acaba = agora + agenda[i].ms;
    }
    for (int k = i + 1; k < marcados; k++) agenda[k - 1] = agenda[k];
    marcados--;
  }
  if (tocando && (!ligado || int32_t(agora - acaba) >= 0)) calar();
}
#else
void somIniciar() {}
void somTocar(Sons &novos, bool) { novos.quantos = 0; }
#endif
