# Documentação da Aplicação

## Visão geral

O projeto implementa o jogo **Levante a Bandeira** com três Arduinos que se
comunicam por rádio nRF24L01:

- **Placas de bandeira** (`MYIP` 48 e 37): cada placa representa uma bandeira
  (37 é a vermelha, à esquerda; 48 é a branca, à direita) e tem um sensor ultrassônico HC-SR04 voltado para cima. O jogador
  "levanta" a bandeira colocando a mão sobre o sensor; a placa percebe a
  aproximação e avisa o mestre pelo rádio.
- **Placa mestre** (`MYIP` 23): sorteia qual bandeira deve ser levantada,
  recebe os pacotes das placas de bandeira, confere a resposta, acende um LED
  quando o jogador acerta e controla tempo, pontos e vidas. Ligada ao
  computador por USB, ela imprime os eventos do jogo e os pacotes recebidos na
  serial.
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
| LED + resistor de ~220 Ω | somente na placa mestre |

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
| LED (mestre) | ânodo, via resistor | D2 |

O LED embutido do Nano (D13) não é usado para sinalização, pois o D13 é o SCK
do barramento SPI do rádio.

## Firmware (`arduino/`)

Todas as placas usam o mesmo sketch. A única linha que muda entre elas é a
constante `MYIP` no topo de `arduino.ino`; o `MYID` e o papel da placa são
derivados dela:

| `MYIP` | `MYID` | Papel |
| --- | --- | --- |
| 48 | 1 | Bandeira branca, à direita |
| 37 | 2 | Bandeira vermelha, à esquerda |
| 23 | 0 (`ID_MESTRE`) | Mestre |

### Gravação

1. Instale a biblioteca **RF24** pelo Gerenciador de Bibliotecas da IDE.
2. Selecione **Placa: Arduino Nano** e **Processador: ATmega328P (Old
   Bootloader)**.
3. Ajuste `MYIP` em `arduino.ino` para a placa que será gravada (48, 37 ou 23).
4. Faça o upload. O Monitor Serial usa **115200 baud**.

### Módulos

| Arquivo | Responsabilidade |
| --- | --- |
| `arduino.ino` | Define `MYIP`/`MYID`, inicializa serial, rádio, sensor e LED, e contém `game(id)`, o laço do jogo de cada papel. O `loop()` chama `game(MYID)`. |
| `game.h` / `game.cpp` | Constantes do jogo (limiares, tempos, vidas, pino do LED) e funções auxiliares: `bandeira_levantada()` (histerese da mão sobre o sensor), `sortear_bandeira()`, `tempo_da_rodada()` e `reset()`. |
| `sensor_distancia.cpp` | `setupSensor()` configura TRIG/ECHO; `distancia_objeto()` dispara o pulso do HC-SR04 e retorna a distância em centímetros, ou `0` se não houver eco em 25 ms. |
| `radio.cpp` | Configuração do nRF24L01 e protocolo de acesso ao meio (descrito abaixo). |

## Regras do jogo

### Placa de bandeira

A placa mede a distância a cada 60 ms. Com a histerese abaixo, a bandeira não
oscila quando a mão fica perto do limite:

| Estado atual | Condição | Novo estado |
| --- | --- | --- |
| Abaixada | 2 cm < distância < 40 cm (`LIMIAR_LEVANTA_CM`) | Levantada |
| Levantada | distância > 45 cm (`LIMIAR_ABAIXA_CM`) ou sem eco | Abaixada |

A placa envia **um pacote por levantada**, na transição de abaixada para
levantada. Para levantar de novo, o jogador tira a mão e a coloca outra vez.

### Placa mestre

1. Sorteia a bandeira da rodada (1 = direita, 2 = esquerda) e imprime
   `JOGO CMD n`.
2. Espera a resposta por uma janela de `max(5000 − 400 × pontos, 1500)` ms:
   5000 ms na primeira rodada, 400 ms a menos a cada acerto, até o mínimo de
   1500 ms.
3. Só considera pacotes DATA endereçados a ela; o byte 3 indica a bandeira.
4. **Acerto:** soma um ponto e acende o LED (D2) por 500 ms.
5. **Erro** (bandeira errada ou tempo esgotado): o jogador perde uma das 3
   vidas.
6. Sem vidas, imprime a pontuação final, espera 3 s e começa um novo jogo.

Os valores ficam em `game.h` e podem ser ajustados nos testes com o hardware.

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
| 4 | Dados | Distância medida pelo sensor, em cm |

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

A placa mestre imprime os eventos do jogo em linhas que começam com `JOGO`:

| Linha | Significado |
| --- | --- |
| `JOGO INICIO` | Começou um novo jogo (3 vidas, 0 pontos). |
| `JOGO CMD 1` | Bandeira sorteada para a rodada: 1 = branca, à direita (placa 48); 2 = vermelha, à esquerda (placa 37). |
| `JOGO ACERTO pontos=3 tempo=3800` | Resposta correta; pontuação atual e janela da próxima rodada em ms. |
| `JOGO ERRO motivo=tempo vidas=2` | Resposta errada (`motivo=bandeira`) ou tempo esgotado (`motivo=tempo`); vidas restantes. |
| `JOGO FIM pontos=7` | Acabaram as vidas; pontuação final. |

Quando a placa recebe um pacote de dados, ela imprime uma linha no formato:

```text
Rcvd 5 Destino: 23 Origem: 48 Controle: 2 Dados: 1 : 12
```

Também são impressas mensagens de diagnóstico, como `CTS enviado`,
`Confirmacao ACK recebida`, `Meio ocupado` e, nas placas de bandeira,
`Bandeira levantada`.

### Depuração

Em `game.h`, duas chaves ajudam a acompanhar a comunicação entre as placas.
Nenhuma delas altera o protocolo do `radio.cpp`.

| Constante | Efeito |
| --- | --- |
| `DEBUG_JOGO 1` | Imprime linhas `DBG ...` na serial (ligado por padrão). Use `0` para desligar. |
| `TESTE_ENVIO_CONTINUO 1` | A placa de bandeira ignora o sensor e envia um pacote a cada `INTERVALO_TESTE_MS` (1 s). Serve para testar só o rádio. |

Linhas impressas com `DEBUG_JOGO` ligado:

| Placa | Linha | Significado |
| --- | --- | --- |
| Todas | `DBG placa MYIP=37 MYID=2 papel=bandeira` | Confirma o firmware e o papel gravados na placa. |
| Bandeira | `DBG dist=8.50 cm levantada=1` | Distância medida e estado da bandeira (a cada 500 ms e em toda mudança). |
| Bandeira | `DBG envia origem=37 destino=23 bandeira=2` | Início do envio ao mestre. |
| Bandeira | `DBG envia terminou em 64 ms` | Duração do handshake RTS/CTS/DATA/ACK. |
| Mestre | `DBG pacote destino=23 origem=37 controle=2 dado=2 aceito` | Último pacote lido por `receber()`; `ignorado` quando não é um DATA para o mestre. |
| Mestre | `DBG rodada: 160 chamadas de receber em 5002 ms, resposta=0` | Resumo da janela de resposta da rodada. |

A sequência esperada de um envio bem-sucedido é:

```text
Bandeira:  Bandeira levantada → DBG envia ... → Confirmacao CTS recebida
           → Confirmacao ACK recebida → DBG envia terminou em N ms
Mestre:    CTS enviado → ACK enviado → Rcvd 5 Destino: 23 Origem: 37 ...
           → DBG pacote ... aceito → JOGO ACERTO / JOGO ERRO motivo=bandeira
```

## Backend e frontend

O backend classifica como pacote as linhas que seguem o formato `Rcvd ...
Destino: ... Origem: ... Controle: ... Dados: ...` e como evento de jogo as
linhas `JOGO ...` descritas acima. Outras linhas, como mensagens de
confirmação e diagnóstico, também são mostradas, mas como mensagens comuns. A aplicação apenas lê a saída serial da placa e não envia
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

No Linux e no macOS, `./iniciar.sh` faz os dois passos abaixo de uma vez: cria
o ambiente virtual e instala as dependências na primeira execução, inicia o
backend na porta 8000 e o frontend na porta 5500 e encerra os dois com
**Ctrl+C**. Se um dos servidores não conseguir iniciar (por exemplo, porta já
em uso), o script encerra o outro.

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
`http://127.0.0.1:5500` no navegador. Em outra máquina da mesma rede, use o IP
desta (por exemplo `http://172.16.1.X:5500`): o `http.server` e o backend escutam
em todas as interfaces, e a página chama a API no mesmo IP pelo qual foi aberta,
na porta 8000. As portas 5500 e 8000 precisam estar liberadas no firewall. Com o backend em execução, atualize a
lista de portas, selecione a porta do Arduino e pressione **Conectar**.

### Página do jogo

A página **Jogar Levante a bandeira** (`game.html`) acompanha a partida
conduzida pela placa mestre. A conexão com a placa é feita na página do monitor
serial; a página do jogo consulta o backend a cada 250 ms e mostra:

- qual bandeira levantar, pela cor e pelo lado: "Levante a VERMELHA"
  (← esquerda, `JOGO CMD 2`) ou "Levante a BRANCA" (direita →, `JOGO CMD 1`);
- os painéis das duas bandeiras, sempre nas suas cores: o painel pedido fica
  com um contorno azul e o outro fica apagado;
- o tempo restante da rodada, calculado com a mesma regra do firmware; a barra
  muda de cor no último segundo;
- o resultado da rodada: acerto, bandeira errada (indicando qual foi
  levantada) ou tempo esgotado;
- pontos, vidas e número da rodada, e a pontuação final ao fim do jogo.

Se o backend não estiver conectado à placa mestre, a página exibe um aviso com
o caminho para conectar.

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

Cada evento tem `type` igual a `packet`, `game`, `log` ou `error`. Nos eventos
`game`, o campo `game` traz a linha já interpretada, por exemplo:

```json
{"event": "cmd", "bandeira": 1}
{"event": "erro", "motivo": "tempo", "vidas": 2}
```

### Testes

Com o ambiente virtual ativo, execute na raiz do projeto:

```bash
python -m unittest discover -s backend -v
```
