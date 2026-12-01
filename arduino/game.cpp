#include "game.h"
#include "sensor_distancia.h"

const byte MAX_VIDA = 3;// Número máximo de vida

//TODO: sortear_bandeira e reset
int sortear_bandeira(){
    return millis() % 2;
}

void reset(int* dificuldade, int* vidas){
    *dificuldade = 0;
    *vidas = MAX_VIDA;
}

float calibrar(){
    return distacia_objeto();
}

bool ergueu_bandeira(float margem_erro, float limiar, float distancia){
    if (distancia - margem_erro < limiar) {
        return true;
    } 
    return false;
}