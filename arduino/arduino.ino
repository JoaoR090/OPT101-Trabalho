#include "radio.h"
#include "sensor_distancia.h"
#include "game.h"

extern const byte MYIP = 48;// IP da plaqunha temos as plaquinhas 23, 37 e 48
const byte MYID = 1;// 1 é o 48 e o 2 é o 37

void setup() {
  Serial.begin(115200);
  while (!Serial) {
    // some boards need to wait to ensure access to serial over USB
  }

  setupRadio();
  setupSensor();
}

byte payload[5] = {0, 0, 0, 0, 0};// Vetor de 5 bytes denominado payload

void envia_distancia(float distancia){
  payload[3] = MYID;
  payload[4] = (byte)distancia;
  envia(&payload[0], 5, 23);// Enviamos o payload com tamanho 5 para o endereço 37 com dados
}

void game(float margem_erro, int id){
    if(id == 1 || id == 2) {
        float limiar = calibrar();
        while(1) {
            float distancia = distancia_objeto();
            if (ergueu_bandeira(margem_erro, limiar, distancia)) {
                envia_distancia(distancia);
            }
        }
    } else {
        int dificuldade = 0;
        int vidas = MAX_VIDA;
        unsigned long int tempo_de_espera = 5000;
        while(1) {
            id_bandeira = sortear_bandeira();
            //TODO: liga led
            unsigned long int tempo_inicial = millis();
            while(milis() - tempo_inicial < ((tempo_de_espera - ((dificuldade * 400) % 4500)) )) {
                receber(&payload, 5);
                if (payload[3] == id_bandeira &&) {
                    dificuldade += 1;
                    break;
                }
            }

            if(milis() - tempo_inicial < ((tempo_de_espera - ((dificuldade * 400) % 4500)) )) {
                vidas -= 1;
                if (vidas <= 0) {
                    reset(&dificuldade, &vidas);
                }
            }
        }
    }
}

void loop() {
  game()
}
