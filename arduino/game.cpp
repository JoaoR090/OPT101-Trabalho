#include "game.h"

// Sorteia a bandeira da rodada: 1 (branca, à direita, placa 48) ou 2 (vermelha, à esquerda, placa 37)
byte sortear_bandeira(){
    return random(1, 3);
}

// Janela de resposta da rodada: diminui a cada acerto até o tempo mínimo
unsigned long tempo_da_rodada(int dificuldade){
    long tempo = TEMPO_INICIAL_MS - (long)REDUCAO_ACERTO_MS * dificuldade;
    if (tempo < TEMPO_MINIMO_MS) {
        return TEMPO_MINIMO_MS;
    }
    return tempo;
}

void reset(int* dificuldade, int* vidas){
    *dificuldade = 0;
    *vidas = MAX_VIDA;
}

// Retorna o novo estado da bandeira a partir do estado atual e da distância (cm).
// distancia == 0 significa que o sensor não recebeu eco (nada sobre ele).
bool bandeira_levantada(bool levantada, float distancia){
    if (!levantada) {
        return distancia > DISTANCIA_MINIMA_CM && distancia < LIMIAR_LEVANTA_CM;
    }
    return !(distancia == 0 || distancia > LIMIAR_ABAIXA_CM);
}
