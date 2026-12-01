#include "radio.h"
#include "sensor_distancia.h"
#include "game.h"

// Única linha que muda entre as placas: 48 = bandeira direita, 37 = bandeira esquerda, 23 = mestre
<<<<<<< HEAD
extern const byte MYIP = 37;
=======
extern const byte MYIP = 23;
>>>>>>> e38bd038c1307ce3175ff69c5a5ba8f999169ed2
// Derivado do MYIP: 1 = direita (48), 2 = esquerda (37), 0 (ID_MESTRE) = mestre (23)
const byte MYID = (MYIP == 48) ? 1 : (MYIP == 37) ? 2 : ID_MESTRE;

void setup() {
  Serial.begin(115200);
  while (!Serial) {
    // some boards need to wait to ensure access to serial over USB
  }

  setupRadio();
  setupSensor();

  if (MYID == ID_MESTRE) {
    pinMode(PINO_LED, OUTPUT);
    digitalWrite(PINO_LED, LOW);
    randomSeed(analogRead(A0));// A0 desconectado gera uma semente diferente a cada boot
  }

  if (DEBUG_JOGO) {// Confirma qual firmware/papel foi gravado nesta placa
    Serial.print(F("DBG placa MYIP="));
    Serial.print(MYIP);
    Serial.print(F(" MYID="));
    Serial.print(MYID);
    Serial.print(F(" papel="));
    Serial.println(MYID == ID_MESTRE ? F("mestre") : F("bandeira"));
  }
}

byte payload[5] = {0, 0, 0, 0, 0};// Vetor de 5 bytes denominado payload

void envia_distancia(float distancia){
  payload[3] = MYID;
  payload[4] = (byte)distancia;
  unsigned long inicio = millis();
  if (DEBUG_JOGO) {
    Serial.print(F("DBG envia origem="));
    Serial.print(MYIP);
    Serial.print(F(" destino="));
    Serial.print(IP_MESTRE);
    Serial.print(F(" bandeira="));
    Serial.println(MYID);
  }
  envia(&payload[0], 5, IP_MESTRE);// Enviamos o payload com tamanho 5 para o mestre
  if (DEBUG_JOGO) {// Mostra quanto tempo o handshake RTS/CTS/DATA/ACK levou
    Serial.print(F("DBG envia terminou em "));
    Serial.print(millis() - inicio);
    Serial.println(F(" ms"));
  }
}

// Mostra o último pacote que receber() deixou no payload (zerado = nada chegou)
void log_pacote_recebido(bool aceito){
  if (!DEBUG_JOGO || (payload[0] == 0 && payload[1] == 0 && payload[2] == 0)) {
    return;
  }
  Serial.print(F("DBG pacote destino="));
  Serial.print(payload[0]);
  Serial.print(F(" origem="));
  Serial.print(payload[1]);
  Serial.print(F(" controle="));
  Serial.print(payload[2]);
  Serial.print(F(" dado="));
  Serial.print(payload[3]);
  Serial.println(aceito ? F(" aceito") : F(" ignorado"));
}

void game(byte id){
    if(id != ID_MESTRE) {
        bool levantada = false;
        unsigned long ultimo_log = 0;
        while(1) {
            if (TESTE_ENVIO_CONTINUO) {// Testa só o rádio, sem depender do sensor
                Serial.println(F("DBG teste de envio continuo"));
                envia_distancia(0);
                delay(INTERVALO_TESTE_MS);
                continue;
            }
            float distancia = distancia_objeto();
            bool levantada_agora = bandeira_levantada(levantada, distancia);
            if (DEBUG_JOGO && (levantada_agora != levantada || millis() - ultimo_log >= INTERVALO_LOG_DIST_MS)) {
                ultimo_log = millis();
                Serial.print(F("DBG dist="));
                Serial.print(distancia);
                Serial.print(F(" cm levantada="));
                Serial.println(levantada_agora);
            }
            if (levantada_agora && !levantada) {// Envia só na transição abaixada -> levantada
                Serial.println(F("Bandeira levantada"));
                envia_distancia(distancia);
            }
            levantada = levantada_agora;
            delay(INTERVALO_LEITURA_MS);
        }
    } else {
        int dificuldade;// Também é a pontuação: aumenta 1 a cada acerto
        int vidas;
        reset(&dificuldade, &vidas);
        Serial.println(F("JOGO INICIO"));
        while(1) {
            byte id_bandeira = sortear_bandeira();
            unsigned long limite = tempo_da_rodada(dificuldade);
            Serial.print(F("JOGO CMD "));
            Serial.println(id_bandeira);

            // Espera a resposta de uma das bandeiras até o fim da janela
            byte resposta = 0;
            unsigned int chamadas_receber = 0;
            unsigned long tempo_inicial = millis();
            while(resposta == 0 && millis() - tempo_inicial < limite) {
                memset(payload, 0, sizeof(payload));// Descarta dados da rodada anterior
                receber(payload, 5);
                chamadas_receber++;
                // Só vale um pacote DATA endereçado ao mestre (um RTS sozinho não conta)
                if (payload[0] == MYIP && payload[2] == CONTROLE_DATA) {
                    resposta = payload[3];
                }
                log_pacote_recebido(resposta != 0);
            }
            if (DEBUG_JOGO) {
                Serial.print(F("DBG rodada: "));
                Serial.print(chamadas_receber);
                Serial.print(F(" chamadas de receber em "));
                Serial.print(millis() - tempo_inicial);
                Serial.print(F(" ms, resposta="));
                Serial.println(resposta);
            }

            if (resposta == id_bandeira) {
                dificuldade += 1;
                Serial.print(F("JOGO ACERTO pontos="));
                Serial.print(dificuldade);
                Serial.print(F(" tempo="));
                Serial.println(tempo_da_rodada(dificuldade));
                digitalWrite(PINO_LED, HIGH);
                delay(LED_ACERTO_MS);
                digitalWrite(PINO_LED, LOW);
            } else {
                vidas -= 1;
                Serial.print(F("JOGO ERRO motivo="));
                Serial.print(resposta == 0 ? F("tempo") : F("bandeira"));
                Serial.print(F(" vidas="));
                Serial.println(vidas);
                if (vidas <= 0) {
                    Serial.print(F("JOGO FIM pontos="));
                    Serial.println(dificuldade);
                    delay(PAUSA_FIM_MS);
                    reset(&dificuldade, &vidas);
                    Serial.println(F("JOGO INICIO"));
                }
            }
        }
    }
}

void loop() {
  game(MYID);
}
