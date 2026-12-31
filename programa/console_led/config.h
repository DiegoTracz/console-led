// O que muda de uma montagem para outra. O resto se acerta na página, em Ajustes.
#pragma once

#define PINO_LEDS 5          // DIN da primeira matriz, pelo resistor de 330 Ω
#define PINO_BUZZER 6        // -1 se não houver buzzer
#define BUZZER_ATIVO_BAIXO 1 // 1: o módulo toca com o pino em 0 e cala em 1 (o comum, com transistor PNP). 0: o contrário

#define REDE_NOME "Console LED"
#define REDE_SENHA ""        // vazia: rede aberta. Com senha, use de 8 a 63 caracteres
#define REDE_CANAL 1

// Para o console entrar no Wi-Fi de casa em vez de criar o próprio. O endereço sai no monitor serial, e
// http://console-led.local também serve. Se não conseguir entrar em 20 s, ele cria a rede dele.
#ifndef CASA_NOME
#define CASA_NOME ""
#define CASA_SENHA ""
#endif
