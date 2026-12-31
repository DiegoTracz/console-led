// A mesa inteira para o navegador: a página manda as mesmas mensagens que o celular manda à ESP32.
#include <cstddef>
#include "../console_led/mesa.h"

void operator delete(void *) noexcept {}
void operator delete(void *, size_t) noexcept {}

static Mesa mesa;
static Quadro quadro;
static Sons sons;
static char texto[400];

#define PARA_A_PAGINA(nome) extern "C" __attribute__((export_name(#nome)))

PARA_A_PAGINA(semear) void semear(uint32_t v) { mesa.semear(v); }
PARA_A_PAGINA(texto) char *ondeTexto() { return texto; }
PARA_A_PAGINA(mandar) int mandar(uint32_t quem) { return mesa.mensagem(quem, texto); }
PARA_A_PAGINA(estado) int estado(uint32_t quem) { return mesa.estado(quem, texto, sizeof texto); }
PARA_A_PAGINA(avancar) void avancar(uint32_t ms) { mesa.avancar(ms); }
PARA_A_PAGINA(desenhar) const Quadro *desenhar() {
  mesa.desenhar(quadro);
  return &quadro;
}
PARA_A_PAGINA(recolherSons) const Sons *recolherSons() {
  sons = mesa.sons;
  mesa.sons.quantos = 0;
  return &sons;
}
