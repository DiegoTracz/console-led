#pragma once
#include "mesa.h"

// A mesa é mexida por duas tarefas (a do jogo e a da rede): quem encosta nela segura a trava.
void travar();
void soltar();

bool redeIniciar(Mesa &mesa);
// Manda o estado a quem está atrasado e o quadro a quem assiste. Chamar com a mesa travada.
void redeAvisar(const Quadro &q);
