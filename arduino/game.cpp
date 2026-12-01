#include "game.h"
#include "sensor_distancia.h"
#include "radio.h"

//TODO: sortear_bandeira e reset

void game(float margem_erro, int id){
    if(id == 1 || id == 2) {
        float limiar = calibrar();
        while(1) {
            if (ergueu_bandeira(margem_erro, limiar)) {
                envia_distancia();
            }
        }
    } else {
        byte payload[5] = {0, 0, 0, 0, 0}
        int dificuldade = 0;
        int vidas = 3;
        unsigned long int tempo_de_espera = 5000;
        while(1) {
            id_bandeira = sortear_bandeira(dificuldade);
            unsigned long int tempo_inicial = millis();
            while(milis() - tempo_inicial < ((tempo_de_espera - ((dificuldade * 100) % 4000)) )) {
                receber(&payload, 5);
                if (payload[3] == id_bandeira) {
                    dificuldade += 1;
                    id_bandeira = sortear_bandeira(dificuldade);
                    break;
                }
            }

            if(milis() - tempo_inicial < ((tempo_de_espera - ((dificuldade * 100) % 4000)) )) {
                vidas -= 1;
                if (vidas <= 0) {
                    reset(&dificuldade, &vidas);
                }
            }
        }
    }
}

float calibrar(){
    return distacia_objeto();
}

bool ergueu_bandeira(float margem_erro, float limiar){
    if (distancia_objeto() - margem_erro < limiar) {
        return true;
    } 
    return false;
}