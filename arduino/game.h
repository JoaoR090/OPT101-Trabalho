#pragma once
#include <Arduino.h>

#define ID_MESTRE 0  // MYID da placa mestre
#define IP_MESTRE 23 // MYIP da placa mestre

const byte MAX_VIDA = 3;// Número máximo de vida

// Placa de bandeira: a mão sobre o sensor "levanta" a bandeira.
// A histerese entre os dois limiares evita que a bandeira oscile na borda.
#define DISTANCIA_MINIMA_CM 2   // abaixo disso a leitura do HC-SR04 não é confiável
#define LIMIAR_LEVANTA_CM 15    // mão a menos de 15 cm: bandeira levantada
#define LIMIAR_ABAIXA_CM 20     // mão a mais de 20 cm (ou sem eco): bandeira abaixada
#define INTERVALO_LEITURA_MS 60 // intervalo mínimo recomendado entre medições do HC-SR04

// Placa mestre
#define PINO_LED 2              // LED externo (o D13 embutido é o SCK do rádio)
#define CONTROLE_DATA 2         // valor do byte de controle de um pacote DATA (radio.cpp)
#define TEMPO_INICIAL_MS 5000   // janela de resposta da primeira rodada
#define REDUCAO_ACERTO_MS 400   // a janela diminui a cada acerto
#define TEMPO_MINIMO_MS 1500    // margem para o handshake RTS/CTS/DATA/ACK
#define LED_ACERTO_MS 500       // tempo que o LED fica aceso após um acerto
#define PAUSA_FIM_MS 3000       // pausa entre o fim de um jogo e o próximo

// Depuração (não altera o protocolo do radio.cpp)
#define DEBUG_JOGO 1             // 1: imprime linhas "DBG ..." na serial; 0: desliga
#define TESTE_ENVIO_CONTINUO 0   // 1: a bandeira envia a cada INTERVALO_TESTE_MS, sem usar o sensor
#define INTERVALO_TESTE_MS 1000
#define INTERVALO_LOG_DIST_MS 500 // intervalo entre as linhas "DBG dist" da bandeira

void game(byte id);
unsigned long tempo_da_rodada(int dificuldade);
byte sortear_bandeira();
void reset(int* dificuldade, int* vidas);
bool bandeira_levantada(bool levantada, float distancia);
