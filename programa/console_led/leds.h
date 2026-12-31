#pragma once
#include "tela.h"

bool ledsIniciar();
void ledsMostrar(const Quadro &q, const uint8_t *ponto, const Ajustes &a);

void somIniciar();
// Recolhe os sons novos e toca o que começou por último. Chamar a cada volta.
void somTocar(Sons &novos, bool ligado);
