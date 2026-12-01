#include "sensor_distancia.h"

#define PINO_TRIGGER 4
#define PINO_ECHO 5
#define TIMEOUT_ECO_US 25000UL // ~4 m de alcance; evita bloquear o laço por 1 s

void setupSensor() {
   pinMode(PINO_TRIGGER, OUTPUT);
   pinMode(PINO_ECHO, INPUT);

}  // setup

// Retorna a distância em centímetros, ou 0 quando não há eco dentro do timeout.
float distancia_objeto() {

  // Envia um pulso de 10us no Trigger
  digitalWrite(PINO_TRIGGER, LOW);
  delayMicroseconds(2);
  digitalWrite(PINO_TRIGGER, HIGH);
  delayMicroseconds(10);
  digitalWrite(PINO_TRIGGER, LOW);

  // Lê o tempo de retorno do pulso no Echo (0 se estourar o timeout)
  unsigned long duracao = pulseIn(PINO_ECHO, HIGH, TIMEOUT_ECO_US);

  // Converte o tempo em distância (cm): velocidade do som ~0,034 cm/us, ida e volta
  float distancia = duracao * 0.034 / 2;

  return distancia;
}
