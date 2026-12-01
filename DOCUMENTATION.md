# Documentação da Aplicação

## Visão geral

O projeto implementa o jogo **Levante a Bandeira** com três Arduinos que se
comunicam por rádio nRF24L01:

- **Placas de bandeira** (`MYIP` 48 e 37): o jogador segura uma em cada mão.
  Cada placa representa uma bandeira (vermelha ou branca) e tem um sensor
  ultrassônico HC-SR04. Quando o jogador levanta a placa, o sensor mede uma
  distância diferente da distância calibrada. Se a diferença ultrapassar a
  tolerância, a bandeira é considerada levantada e a placa avisa o mestre pelo
  rádio.
- **Placa mestre** (`MYIP` 23): recebe os pacotes das placas de bandeira,
  identifica qual bandeira foi levantada e conduz o jogo. Ligada ao computador
  por USB, ela também imprime os pacotes recebidos na serial.
- **Backend** (`backend/`): um servidor Python que encontra portas seriais,
  conecta ao Arduino a **115200 baud**, lê as mensagens enviadas pela placa e
  disponibiliza os dados por uma API HTTP.
- **Frontend** (`frontend/`): uma página web para selecionar a porta, conectar
  ou desconectar, ver o estado da conexão e acompanhar as mensagens recebidas,
  além de uma página do jogo.

```text
 [Bandeira 48] ──┐
                 ├── nRF24L01 ──► [Mestre 23] ── USB serial ──► backend ──► frontend
 [Bandeira 37] ──┘
```

## Hardware

| Item | Detalhe |
| --- | --- |
| Placa | Arduino Nano |
| Processador | ATmega328P (Old Bootloader) |
| Rádio | nRF24L01 |
| Sensor de distância | HC-SR04 (somente nas placas de bandeira) |

### Pinagem

| Componente | Pino do módulo | Pino do Arduino |
| --- | --- | --- |
| nRF24L01 | CE | D7 |
| nRF24L01 | CSN | D8 |
| nRF24L01 | SCK / MOSI / MISO | D13 / D11 / D12 (SPI) |
| nRF24L01 | VCC | 3,3 V |
| HC-SR04 | TRIG | D4 |
| HC-SR04 | ECHO | D5 |
| HC-SR04 | VCC | 5 V |

## Firmware (`arduino/`)

Todas as placas usam o mesmo sketch. O papel de cada uma é definido pelas
constantes no topo de `arduino.ino`:

| `MYIP` | `MYID` | Papel |
| --- | --- | --- |
| 48 | 1 | Bandeira |
| 37 | 2 | Bandeira |
| 23 | — | Mestre |

### Gravação

1. Instale a biblioteca **RF24** pelo Gerenciador de Bibliotecas da IDE.
2. Selecione **Placa: Arduino Nano** e **Processador: ATmega328P (Old
   Bootloader)**.
3. Ajuste `MYIP` e `MYID` em `arduino.ino` para a placa que será gravada.
4. Faça o upload. O Monitor Serial usa **115200 baud**.

### Módulos

| Arquivo | Responsabilidade |
| --- | --- |
| `arduino.ino` | Define `MYIP`/`MYID`, inicializa serial, rádio e sensor, e no `loop()` envia a distância medida para o mestre (placa 23) a cada 50 ms. |
| `sensor_distancia.cpp` | `setupSensor()` configura TRIG/ECHO; `distancia_objeto()` dispara o pulso do HC-SR04 e converte o tempo de eco em distância. |
| `radio.cpp` | Configuração do nRF24L01 e protocolo de acesso ao meio (descrito abaixo). |
| `game.cpp` | Lógica do jogo: na placa de bandeira, calibra a distância de referência e detecta quando a bandeira é levantada (`calibrar`, `ergueu_bandeira`); na placa mestre, sorteia a bandeira, aguarda a resposta dentro de um tempo que diminui com a dificuldade e controla as vidas do jogador. |

### Configuração do rádio

| Parâmetro | Valor |
| --- | --- |
| Canal | 30 |
| Taxa | 250 kbps |
| Potência | `RF24_PA_MAX` |
| Tamanho do payload | 5 bytes |
| Auto-ACK do chip | desativado |
| CRC | desativado |
| Endereço dos pipes | `0x3030303030` (o mesmo para todas as placas) |

Como todas as placas usam o mesmo endereço físico, o destinatário é identificado
por software, no primeiro byte do pacote.

### Formato do pacote

| Byte | Campo | Conteúdo |
| --- | --- | --- |
| 0 | Destino | `MYIP` da placa de destino |
| 1 | Origem | `MYIP` de quem envia |
| 2 | Controle | `0` RTS, `1` CTS, `2` DATA, `3` ACK |
| 3 | Dados | `MYID` da placa de bandeira (identifica qual bandeira) |
| 4 | Dados | Distância medida pelo sensor |

Os pacotes CTS e ACK usam apenas os 3 primeiros bytes (cabeçalho).

### Protocolo de acesso ao meio

O protocolo é próprio e implementado em `radio.cpp`:

1. **Carrier sense** (`carrierSense`): antes de transmitir, a placa escuta o
   meio por alguns microssegundos e verifica se há portadora. Se o meio estiver
   ocupado, espera e tenta de novo com um tempo de espera crescente.
2. **RTS → CTS** (`enviaDADO_RTS` com `RTS`): o remetente pede permissão para
   transmitir e aguarda o CTS do destino (`confirmacaoCTS_ACK`).
3. **DATA → ACK** (`enviaDADO_RTS` com `DATA`): com o CTS recebido, envia os
   dados e aguarda o ACK.
4. **Recepção** (`receber`): o destino espera um RTS endereçado a ele, responde
   com CTS (`enviaCTS_ACK`), espera o DATA, responde com ACK e imprime o pacote
   na serial (`printPacote`).

`envia()` executa a sequência completa do lado do remetente.

### Saída serial

Quando a placa recebe um pacote de dados, ela imprime uma linha no formato:

```text
Rcvd 5 Destino: 23 Origem: 48 Controle: 2 Dados: 1 : 12
```

Também são impressas mensagens de diagnóstico, como `CTS enviado`,
`Confirmacao ACK recebida` e `Meio ocupado`.

## Backend e frontend

O backend classifica como pacote as linhas que seguem o formato `Rcvd ...
Destino: ... Origem: ... Controle: ... Dados: ...`. Outras linhas, como
mensagens de confirmação e diagnóstico, também são mostradas, mas como
mensagens comuns. A aplicação apenas lê a saída serial da placa e não envia
comandos para ela.

### O que é necessário

- Python 3 instalado.
- Arduino conectado ao computador por USB e executando o programa do projeto.
- Permissão do sistema para acessar a porta serial.
- Uma porta USB serial disponível. No Linux, pode ser necessário adicionar o
  usuário ao grupo que tem acesso à porta (frequentemente `dialout`) e entrar
  novamente na sessão.
- O Monitor Serial da IDE do Arduino fechado enquanto a aplicação estiver
  conectada. Em geral, uma porta serial não pode ser aberta por dois programas
  ao mesmo tempo.

Não é necessário instalar dependências JavaScript: o frontend usa HTML, CSS e
JavaScript nativos do navegador. O backend instala `pyserial` no ambiente
virtual local.

### Como executar

Execute os comandos a partir da pasta raiz do projeto.

#### 1. Preparar e iniciar o backend

Crie o ambiente virtual e instale as dependências:

```bash
python3 -m venv backend/.venv
```

Ative-o:

```bash
# Linux ou macOS
source backend/.venv/bin/activate
```

```powershell
# Windows PowerShell
backend\.venv\Scripts\Activate.ps1
```

Instale as dependências e inicie o servidor:

```bash
python -m pip install -r backend/requirements.txt
python backend/server.py
```

O backend fica disponível em `http://127.0.0.1:8000`. Mantenha esse terminal
aberto enquanto usar a aplicação. Para sair do ambiente virtual depois, execute
`deactivate`.

#### 2. Iniciar o frontend

Abra outro terminal na raiz do projeto e inicie um servidor de arquivos estáticos:

```bash
python3 -m http.server 5500 --directory frontend
```

No Windows, se `python3` não estiver disponível, use `python` no lugar. Abra
`http://127.0.0.1:5500` no navegador. Com o backend em execução, atualize a
lista de portas, selecione a porta do Arduino e pressione **Conectar**.

### Página do jogo

A página **Jogar Levante a bandeira** é uma versão inicial da interface do jogo,
usada para testar o fluxo de partida no navegador. Nela, escolhe-se uma partida
com 2 ou 4 jogadores e informam-se os nomes. O mestre seleciona uma bandeira
vermelha, uma branca ou ambas, e cada jogador ativo reproduz o comando, um de
cada vez, no mesmo dispositivo. Quem escolher uma combinação diferente é
desclassificado, e vence quem permanecer por último. **Nova partida** retorna à
configuração sem afetar o monitor serial ou o backend.

### Uso da tela

- **Atualizar portas** consulta novamente as portas seriais disponíveis.
- **Conectar** abre a porta selecionada em 115200 baud.
- **Desconectar** encerra a conexão serial.
- **Atividade serial** mostra tanto os pacotes identificados quanto as demais
  mensagens recebidas.
- **Limpar tela** limpa as mensagens exibidas no navegador; não altera os dados
  da placa.

### API do backend

O frontend consulta o backend local pelos seguintes endpoints:

| Método | Endpoint | Função |
| --- | --- | --- |
| `GET` | `/api/ports` | Lista as portas seriais disponíveis. |
| `GET` | `/api/status` | Retorna conexão, porta, velocidade, quantidade de pacotes e horário da última atividade. |
| `GET` | `/api/events?after=ID` | Retorna os eventos posteriores ao identificador informado. |
| `POST` | `/api/connect` | Conecta à porta indicada em JSON, por exemplo `{"port": "/dev/ttyACM0"}`. |
| `POST` | `/api/disconnect` | Desconecta da porta serial. |

### Testes

Com o ambiente virtual ativo, execute na raiz do projeto:

```bash
python -m unittest discover -s backend -v
```
