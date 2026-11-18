# Firmware didático V1B — protótipo 0.4.0

Projeto ESP-IDF 5.3.1 separado do launcher de jogos. Inicializa
WS2812 no GPIO48 nos modos 0–3, display SPI nos modos 4–12, áudio I2S nos modos 9–12, os dez botões V1B e USB Serial/JTAG. O display deve estar desconectado nos modos 0–3.
Ao iniciar, lê os parâmetros NVS, mostra três pulsos e executa a atividade salva.
Cor RGB usa ordem GRB e brilho de 1/8 neste protótipo.

O layout de build agora reproduz a tabela V1B **com GBSP**. A imagem do
firmware didático substitui somente `launcher` (`ota_0`, 0x10000). O pacote
web inclui somente esse binário; não inclui bootloader ou tabela de partições.
Ainda é preciso verificar o layout real no console antes de gravar, pois
existem versões com e sem GBSP. Jogos e saves internos permanecem na VFS
somente se seus offsets e layout forem preservados.

Para compilar, no workspace: `source ./gbsp-env.sh`, entrar nesta pasta e
executar `idf.py build`. Depois, executar `python3 tools/package.py`.
O pacote permanece bloqueado para instalação até validação de alimentação,
USB, layout real e retorno ao launcher de jogos. Não gravar este protótipo
em um console de uso sem estratégia de recuperação.

Comandos USB HOL/1: `hello`, `blink.set/get`, `activity.set/get` e
`controls.set/get`, `display.set/get` e `sound.set/get`. As gravações confirmam apenas após `nvs_commit`; o site
exige leitura igual. O identificador de boot permite distinguir reconexão de
reinício. Conferir o LED físico na bancada.

O protocolo HOL/1 é atendido tanto pelo USB Serial/JTAG nativo quanto pela
UART0 (TX GPIO43, RX GPIO44, 115200 baud) ligada à ponte USB serial WCH do
ESP32-S3 DevKit usado na bancada. A versão 0.3.0 respondia apenas na interface
nativa, enquanto a porta de gravação vista no Mac era a ponte WCH.

O encoder RMT veio do exemplo `led_strip` do ESP-IDF 5.3.1, com avisos de
licença preservados.

## Seleção de boot e retorno ao launcher

A tabela possui `otadata` em `0xd000` e o launcher em `ota_0`. Gravar a
imagem didática em `0x10000` não seleciona automaticamente `ota_0` se o
console estiver configurado para iniciar outro aplicativo. A documentação
oficial do ESP-IDF confirma que o bootloader usa `otadata` para escolher o
slot OTA. O instalador precisa ler/identificar o slot atual e preparar a
seleção de `ota_0` sem destruir o estado de retorno. O protótipo atual **não**
faz isso; `installationEnabled` deve permanecer `false`.

Antes de qualquer gravação em bancada, registrar hash da tabela instalada,
backup do launcher em `0x10000`, slot de boot ativo e backup de `otadata`.
Planejar a restauração do launcher aprovado e confirmar jogos/saves depois.
A biblioteca de gravação existente ainda não foi conectada a esse fluxo.

## Pacote de retorno preparado

`manual/v1b/firmware/restore-manifest.json` identifica o launcher aprovado,
extraído do build `a9c8fb9b`. Seus 834.544 bytes foram comparados byte a byte
com o slot `0x10000` da imagem final V1B com GBSP, SHA-256 da imagem completa
`2541189a2ad8a917fb9d775107c92ffc2ee8cabae4f59e1ba592230e8d4f2c24`.
O pacote de retorno também permanece desabilitado: requer diagnóstico físico
de `otadata` e da configuração de boot antes de qualquer gravação.

## Bloco Controles

Modos persistentes: 0 Blink, 1 sorteio de cores a cada toque, 2 cores por
botão, 3 combinações com prioridade. Todos os dez botões usam pull-up e nível
baixo. GPIOs: LEFT 4, DOWN 6, UP 7, RIGHT 21, A 14, B 15, SELECT 16,
START 17, Y 18, X 8. MENU é SELECT+UP; OPTION é SELECT+DOWN. A+B é a
combinação inicial de dois botões de ação. Um segundo toque tem janela de
100 ms para formar combo, com debounce de 30 ms. As 13 cores são salvas em
NVS. `activity.set/get` e `controls.set/get` usam HOL/1. O display deve
permanecer desconectado neste protótipo. Testar a janela e as cores na PCB.

## Blocos Display e Som

Modos 4–8: teste visual, sequência de cores por LEFT/RIGHT, texto ASCII de
até 64 caracteres salvo em NVS, desenho de grade 32 × 24 com direcional,
A para pintar e B para apagar, e galeria de três padrões gerados na flash
sem SD. O display usa SPI2, MOSI 12, CLK 48, DC 47, RESET 3 e backlight 39.
O LED WS2812 não é inicializado nesses modos; ele pode acender como ruído pelo
clock SPI compartilhado, limitação conhecida da V1B.

Modos 9–12: teste de dois tons, som por botão, piano com dez frequências
ajustáveis e Genius com A/B/X/Y. I2S usa BCK 41, WS 42 e DATA 40.
A amplitude digital é limitada; o volume físico deve começar baixo. Os dez
valores de frequência são salvos em NVS. A seleção de modo também é salva,
mas passa a valer somente após reiniciar, para evitar troca elétrica de uso
do GPIO48 durante a execução. Display, som e comportamento do jogo requerem
validação na PCB antes da instalação pelo navegador.

## Bloco Armazenamento

Modos 13–17: conteúdo interno, SD opcional, comparação de origens, mensagem
site → console e composição console → site. As duas mensagens são armazenadas
em NVS com confirmação de commit; `storage.get` lê ambas, presença do SD e
até 64 caracteres de `/sd/test.txt`. `storage.site.set` salva a mensagem do
site. No modo 17, LEFT/RIGHT escolhem letras, UP/DOWN avançam cinco letras,
A acrescenta, B apaga e START salva a mensagem composta. O site a lê por
`storage.get`. Sem cartão SD, o conteúdo interno e a troca USB permanecem
funcionais. SD usa SPI3_HOST, MISO 9, MOSI 11, CLK 13 e CS 10. O módulo e o
cartão devem ser conectados com a alimentação desligada. Montagem e
persistência física ainda não foram verificadas na PCB.
