# OPT101 — Levante a Bandeira

Trabalho desenvolvido para a disciplina **Tópicos Especiais em Interfaces Computacionais**, utilizando **Arduino** e comunicação sem fio com **nRF24L01**.

## 📚 Disciplina

**Tópicos Especiais em Interfaces Computacionais**

## 🎯 Objetivo

O objetivo do trabalho é aprender a usar o meio sem fio com Arduinos. Para isso,
o projeto implementa o jogo **Levante a Bandeira**:

- O jogador tem **duas placas**, cada uma representando uma bandeira. Cada
  placa tem um sensor ultrassônico **HC-SR04** voltado para cima.
- Para levantar uma bandeira, o jogador coloca a mão sobre o sensor da placa
  correspondente. A placa percebe a aproximação e envia essa informação pelo
  rádio **nRF24L01** para uma terceira placa, o **mestre do jogo**.
- O mestre sorteia qual bandeira deve ser levantada, confere a resposta dentro
  de um tempo que diminui a cada acerto, acende um LED quando o jogador acerta
  e controla pontos e vidas.
- A comunicação usa um protocolo próprio com escuta do meio (*carrier sense*) e
  troca **RTS/CTS/DATA/ACK**, implementado em `arduino/radio.cpp`.

## 💻 Tecnologias

- Arduino Nano — processador **ATmega328P (Old Bootloader)**
- Rádio nRF24L01 (biblioteca [RF24](https://github.com/nRF24/RF24))
- Sensor ultrassônico HC-SR04
- C/C++ (Arduino)
- Python 3 + pyserial (backend)
- HTML, CSS e JavaScript nativos (frontend)

## 🔌 Placas

Todas as placas usam o **mesmo sketch**. Antes de gravar, ajuste apenas
`MYIP` no topo de `arduino/arduino.ino`; o papel da placa é derivado dele.

| Placa (`MYIP`) | Papel | `MYID` |
| --- | --- | --- |
| 48 | Bandeira branca, à direita | 1 |
| 37 | Bandeira vermelha, à esquerda | 2 |
| 23 | Mestre do jogo (LED no D2) | 0 |

A pinagem, as regras do jogo e o formato dos pacotes estão em
[DOCUMENTATION.md](./DOCUMENTATION.md).

## 📁 Estrutura

```text
.
├── README.md
├── DOCUMENTATION.md
├── iniciar.sh                 # inicia backend e frontend juntos
├── arduino/
│   ├── arduino.ino            # setup/loop, MYIP/MYID e laço do jogo
│   ├── radio.h / radio.cpp    # nRF24L01 e protocolo RTS/CTS/DATA/ACK
│   ├── sensor_distancia.h/.cpp# leitura do HC-SR04
│   └── game.h / game.cpp      # constantes e funções do jogo
├── backend/
│   ├── requirements.txt
│   ├── server.py              # leitura da serial e API HTTP
│   └── test_server.py
└── frontend/
    ├── index.html / app.js    # monitor serial
    ├── game.html / game.js    # página do jogo
    └── styles.css
```

## 🚀 Executar a aplicação

### Arduino

Na IDE do Arduino, instale a biblioteca **RF24** e selecione:

- **Placa:** Arduino Nano
- **Processador:** ATmega328P (Old Bootloader)

Abra `arduino/arduino.ino`, ajuste `MYIP` para a placa que será gravada e
faça o upload. O Monitor Serial deve usar **115200 baud**.

### Backend e frontend com um comando

No Linux e no macOS, na raiz do projeto, execute:

```bash
./iniciar.sh
```

O script cria o ambiente virtual `backend/.venv` e instala as dependências na
primeira execução, inicia o backend (`http://127.0.0.1:8000`) e o frontend
(`http://127.0.0.1:5500`) e mostra os endereços do monitor serial e da página do
jogo. **Ctrl+C** encerra os dois. As seções abaixo descrevem os mesmos passos
feitos manualmente.

### Acesso por outra máquina da rede

Backend e frontend escutam em todas as interfaces (`0.0.0.0`), então outro
computador na mesma rede abre a aplicação pelo IP da máquina que roda o
`iniciar.sh`, por exemplo `http://172.16.1.X:5500/game.html`. O script mostra
esses endereços ao iniciar. A página chama a API no mesmo IP pelo qual foi
aberta, na porta 8000; as portas **5500** e **8000** precisam estar liberadas
no firewall dessa máquina.

### Backend

O backend usa um ambiente virtual Python próprio e se comunica com o Arduino pela
porta serial USB, em **115200 baud**. Na raiz do projeto, crie e ative o
ambiente virtual e instale as dependências:

```bash
python3 -m venv backend/.venv
source backend/.venv/bin/activate
python -m pip install -r backend/requirements.txt
python backend/server.py
```

O servidor ficará disponível em `http://127.0.0.1:8000`. Para sair do ambiente
virtual, use `deactivate`.

### Frontend

Em outro terminal, na raiz do projeto, sirva os arquivos estáticos:

```bash
python3 -m http.server 5500 --directory frontend
```

Abra `http://127.0.0.1:5500`, atualize a lista de portas e conecte à porta do
Arduino. Feche o Monitor Serial da IDE do Arduino antes de conectar, pois uma
porta serial só pode ser usada por um programa de cada vez.

Os detalhes do firmware, do protocolo de rádio, do frontend e da API estão em
[DOCUMENTATION.md](./DOCUMENTATION.md).

## 👨‍🎓 Trabalho acadêmico

Este projeto foi desenvolvido como atividade acadêmica para a disciplina **Tópicos Especiais em Interfaces Computacionais**.

**Universidade:** Universidade Tecnológica Federal do Paraná
