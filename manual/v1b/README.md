# Manual didático V1B

## Protótipo de interface do bloco Cérebro

O bloco 2 tem quatro atividades individuais: 2.0 (conceitos, componentes e
montagem) e 2.1–2.3 (experimentos). Cada atividade tem um carrossel apenas
para seu conteúdo. A 2.0 tem cinco páginas: cérebro do console, componentes,
preparação e duas páginas de montagem, cada uma com uma imagem. As atividades
2.1–2.3 têm páginas para comportamento, funcionamento e observação. O painel
interativo permanece fixo abaixo de cada carrossel: checklist em 2.0;
prévia e USB nas demais.
A Atividade 2.0 não usa USB.
As duas fotos exibidas são referências do manual anterior, identificadas
como provisórias; ainda faltam fotos e vídeo conferidos da PCB V1B.

Cada experimento tem sua própria prévia e bancada. As atividades 2.1 e 2.2
selecionam o modo Blink já presente no firmware didático e exigem reinício.
A atividade 2.3 salva modo e parâmetros, com confirmação de persistência e
leitura de volta. Nenhuma dessas ações instala firmware pelo navegador.
Links diretos: `#bloco-2-atividade-0` até `#bloco-2-atividade-3`.

## Mesmo fluxo nos outros blocos

Energia, Controles, Display, Som e Armazenamento também têm atividade 0 com
conceitos, componentes e montagem em páginas de conteúdo (uma foto por
página), seguida por checklist fixo. Cada atividade posterior tem três páginas
de conteúdo — resultado esperado, funcionamento e observação — e painel
interativo próprio, que permanece no lugar enquanto o conteúdo muda.
Energia usa prévias conceituais e não oferece transferência USB; a atividade
1.2 continua bloqueada para execução. Os demais blocos selecionam seus modos
no firmware didático já instalado e leem de volta as configurações enviadas.
O cartão SD continua opcional. Fotos da montagem ainda são referências do
manual anterior, explicitamente marcadas na interface.
Na última atividade dos blocos 1–5, o botão inferior leva à atividade 0 do
bloco seguinte. O bloco 6 encerra o percurso com “Fim do manual”.
Na atividade 0 dos blocos 2–6, “Bloco anterior” retorna à última atividade
do bloco anterior. O bloco 1 indica “Início do manual”.

Primeira implementação do roteiro de 17/11/2026. A página é estática, em `manual/v1b/`, e preserva o manual V1A.

## Disponível
- Navegação por seis blocos e links por hash.
- Roteiro das atividades, previsões, conceitos e evidências esperadas.
- Confirmação manual por bloco, persistida separadamente da V1A.
- Prévia local do Blink, iniciada explicitamente pelo usuário, com cor e tempos de 100–5000 ms.

## Próximas entregas
1. Localizar o repositório do firmware e conferir config.h, GPIO48 e conflito com SPI.
2. Validar alimentação e isolamento durante gravação USB na v1b.
3. Implementar firmware didático mínimo: boas-vindas, reinício, Blink e parâmetros persistentes.
4. Definir comunicação versionada: identificação, seleção de atividade, escrita e leitura de parâmetros, confirmação e erros.
5. Integrar instalador e comunicação ao navegador; não simular sucesso antes da confirmação do dispositivo.
6. Conferir fotos reais da v1b e completar procedimentos de montagem e solução de problemas.
7. Implementar controles, display, áudio, armazenamento e diagnóstico integrado.

A inversão dos conversores não está liberada. TP4056, áudio e pinout exigem validação de bancada. O firmware didático e os binários de protótipo estão em `../../firmware/activities` e `firmware/`. A gravação pelo navegador permanece desabilitada até validação física. A comunicação USB de parâmetros pode ser testada em uma placa de bancada já preparada.

## Integração em desenvolvimento — 17/11/2026

Origem confirmada do firmware de jogos: `../rg-launcher-art-v2`, branch
`design/launcher-art-v2`, base `a9c8fb9b`, com alterações locais de pinagem.
Não usar o checkout `../retro-go` como origem do launcher aprovado.

Decisão de hardware V1B: WS2812 e clock do display compartilham GPIO48.
Usar o RGB somente antes do bloco Display, com display desconectado.
Encerrar o driver RGB antes de inicializar SPI. Nas etapas com display,
o LED pode acender involuntariamente; esta limitação foi aceita pelo usuário.
O GPIO38 permanece como indicador de status separado.

`device.mjs` é a primeira camada experimental de comunicação; está ligada à interface de Blink. O código do firmware correspondente está em
`../../firmware/activities`; há pacote verificável e adaptador de gravação, mas a instalação está bloqueada até validação física.
Protocolo proposto: JSON por linha, `protocol: 1`, identificador `id` e
`command`. Respostas devem repetir protocolo e identificador, informar `ok`
e trazer `result` ou `error`. Comandos: `hello`, `blink.set`, `blink.get`.
O hello identifica `firmware: hol-activities`, `board: v1b`, `version` e
`capabilities: [blink]`. Blink usa `color` hexadecimal, `onMs` e `offMs`.
O firmware só deve confirmar `persisted: true` após sucesso na memória
persistente. O cliente exige leitura de volta correspondente. O botão de verificação exige novo `bootId` e leitura após reinício; a observação do LED físico continua obrigatória.

Teste local: `node manual/v1b/tests/device.test.mjs`.
Não há instalação ou gravação física liberada nesta implementação parcial.

## Bloqueio de instalação

A partição `otadata` escolhe o slot de boot. Escrever apenas `launcher` em
`0x10000` não garante que o firmware didático iniciará, e substituir o
launcher exige um caminho testado de restauração. Manter
`installationEnabled: false` até identificar o slot ativo, preservar o
launcher e validar a volta ao firmware de jogos na placa.

## Pacotes preparados para o site

A seção do Blink verifica por SHA-256 tanto o firmware didático quanto o
launcher aprovado de retorno. Ambos os manifestos mantêm
`installationEnabled: false`. Essa verificação comprova a integridade dos
arquivos servidos, não a compatibilidade da placa conectada ou o sucesso de
uma gravação. O diagnóstico de boot está ligado à interface por esptool-js 0.5.6, mas ainda não foi testado na placa. Ele só lê a tabela e `otadata`; não libera gravação.

## Estados da conexão USB

Ao desconectar, a interface desativa salvamento e verificação. Uma nova
tentativa de salvar invalida a confirmação anterior; a verificação após
reinício é consumida uma única vez. O estudante deve observar o LED físico
mesmo quando a leitura dos parâmetros confere.

## Verificação local única

A partir da raiz do repositório, executar `node scripts/check-v1b.mjs`.
O comando roda os testes do manual, confere tamanhos e SHA-256 dos pacotes
de atividades e retorno, exige que ambos continuem bloqueados para
instalação e verifica `git diff --check`. Ele não substitui teste visual,
medição elétrica ou validação no ESP32.

O bundle local de esptool-js 0.5.6 em `vendor/` tem SHA-256
`475e0e98fd051dc11bf34d8f83410764da11f3a0c40ecd33fd9647dc46b098b8`.
Foi obtido da mesma versão usada pelo RetroGo Flasher.

O diagnóstico também lê o slot do launcher em blocos de até 64 KiB e compara
seu SHA-256 ao launcher aprovado. Resultado diferente exige investigação;
mesmo o resultado igual não libera instalação, porque `otadata`, alimentação
e retorno aos jogos ainda precisam de validação física.

## Ilustrações conceituais

`diagrams.mjs` apresenta o caminho da energia e o compartilhamento do GPIO48.
São esquemas didáticos, não mostram posição, polaridade ou orientação física
dos módulos. As fotos de montagem V1B continuam pendentes de conferência.

A prévia do Blink informa a fase atual, a duração da fase e o tempo total do
ciclo. Tempos fora de 100–5.000 ms impedem o início da prévia. O estado muda
em texto além da cor; atualizações rápidas não são anunciadas automaticamente
por leitor de tela a cada pulso.

A cor da prévia aplica a mesma divisão inteira por oito em cada canal RGB
usada pelo firmware didático. O brilho percebido de um LED emissivo não pode
ser reproduzido fielmente na tela; a prévia indica cor e ritmo para previsão.

Ao conectar a um firmware didático V1B, o site lê `blink.get` e preenche os
três controles com os valores salvos no console. Respostas inválidas não são
exibidas como configuração atual e impedem a habilitação do botão de salvar.

## Backup local do launcher

A página oferece leitura somente de `ota_0` (`0x10000`–`0x13ffff`) em blocos
de 64 KiB e baixa os 1.245.184 bytes como arquivo local. Antes da leitura,
confere a tabela de partições instalada com a V1B com GBSP. O conteúdo não é
enviado a um servidor. O download ainda exige teste físico com Web Serial;
ter um backup não libera a gravação do firmware didático.

O botão “Baixar backup do estado de boot” lê `0x8000` (tabela, 3 KiB) e
`0xd000` (`otadata`, 8 KiB) e gera um único JSON local com dados em Base64,
endereços e SHA-256. Ele exige a tabela V1B com GBSP e não altera a flash.
O backup ainda não foi exercitado na PCB; não usar os arquivos para restauração
sem procedimento físico validado.

## Roteiros completos do primeiro marco

`activity-guides.mjs` detalha as atividades 1.1–1.4 e 2.1–2.3 com objetivo,
materiais, previsão, evidência, explicação e solução de problemas. A atividade
1.2 segue bloqueada. As instruções de encaixe e os indicadores do TP4056
continuam condicionados às fotos e medições da PCB V1B.

## Roteiros dos seis blocos

`activity-guides.mjs` agora cobre todas as atividades dos seis blocos com
objetivo, materiais, previsão, evidência, explicação e solução de problemas.
O bloco 6 dispõe de firmware e painel protótipos; a validação física ainda
está pendente. O percurso essencial de armazenamento continua sem SD.

## Firmware do bloco Controles

O firmware didático 0.2.0 implementa modos 3.1, 3.2 e 3.3, seleção de
atividade e 13 cores persistentes. O painel do bloco 3 no site lê e grava
essas escolhas via USB com confirmação e leitura de volta. O display não é
inicializado; a instalação e o comportamento físico ainda exigem validação.

## Firmware dos blocos Display e Som

O firmware didático acrescentou os modos 4–12 e painéis para selecionar
atividade, mensagem e notas. A seleção de modo exige reiniciar. O painel
confere as gravações pela leitura do console. A galeria usa padrões internos
sem cartão SD. Essas atividades ainda não foram testadas na PCB V1B.

## Firmware do bloco Armazenamento

O firmware didático 0.4.0 inclui modos 13–17. O painel do bloco 6 seleciona
atividade, envia mensagem para NVS, lê mensagem composta no console e informa
presença do SD. O percurso essencial funciona sem cartão. A leitura opcional
de `/sd/test.txt` exige cartão FAT preparado. O site compara a leitura após
salvar; a confirmação após reiniciar precisa ser observada na PCB.

O botão “Diagnóstico final de software” lê identificação, modo ativo e
selecionado, Blink, mapa de cores, mensagem do display, notas, mensagens de
armazenamento e estado de verificação do SD. Ele não grava parâmetros nem
substitui a observação física de LED, botões, tela, áudio e alimentação.
