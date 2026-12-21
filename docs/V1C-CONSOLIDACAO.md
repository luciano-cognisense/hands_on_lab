# Consolidação V1C — acompanhamento

Estado: em execução; firmware unificado ainda não entregue.

## Decisões confirmadas

- Em 21/12/2026 o usuário determinou usar os GPIOs da V1B na V1C.
- ESP32-S3 N16R8; objetivo GBSP em 240 MHz, sem declarar 100% universal sem medições.
- Checkout isolado `~/HandsOnLab/v1c-integration`, branch `feat/v1c-firmware-integration`, base `8c0c286`.
- Não gravar dispositivos, apagar NVS/VFS ou substituir trabalhos existentes.
- Atividades precisam de aplicação própria e retorno ao launcher. O layout atual continua provisório: laboratório ocupa ota_0.

## Origem recuperada

| Implementação | Referência |
|---|---|
| Manual, protocolo e atividades | hands_on_lab 8c0c286 |
| GBSP v13 | retro-go 32905962 |
| Defaults GBSP | retro-go 103fb83f |
| Launcher visual publicado | retro-go a9c8fb9b |

As três referências RetroGo não incluem automaticamente modificações dos worktrees. Diffs rastreados de 58 checkouts foram preservados localmente em `~/HandsOnLab/audit-2026-12-21/preservation`, sem publicação. Arquivos não rastreados permanecem nos locais originais; preservação integral deles e inspeção de stashes ainda pendentes.

## Funcionalidades observadas no código

Menu didático com seis blocos e 27 entradas; progresso em NVS `hol_activity/done`; navegação entre atividades usando reinício e estado RTC. Entradas de bancada dos primeiros blocos não equivalem a aplicativos executáveis. Existem apresentações visuais específicas para esses blocos. Não confundir menu do laboratório com integração já concluída ao RetroGo.

GPIOs dos botões: LEFT 4, DOWN 6, UP 7, RIGHT 21, A 14, B 15, SELECT 16, START 17, Y 18, X 8. Display: MOSI 12, CLK 48, DC 47, RESET 3, BL 39. I2S: BCK 41, WS 42, DATA 40. SD: MISO 9, MOSI 11, CLK 13, CS 10. WS2812 compartilha GPIO48 com CLK do display: manter restrições elétricas dos modos de bancada.

## Flash e preservação

Tabela atual: launcher 0x10000/0x130000; retro-core 0x140000/0xe0000; snes9x 0x220000/0xb0000; gwenesis 0x2d0000/0x110000; gbsp 0x3e0000/0xd0000; VFS 0x4b0000/0xb50000. Toda a flash de 16 MB está alocada.

Adicionar uma partição exige medir as imagens e decidir entre redistribuir reservas de apps e reduzir VFS. Não diminuir partição FAT existente e presumir preservação: requer backup lógico, migração e recuperação verificados. `scripts/check-partitions.py` verifica limites, alinhamento, rótulos e sobreposições; não verifica integridade FAT nem compatibilidade elétrica.

## Testes executados

- `node scripts/check-v1b.mjs`: passou com Node 22.23.5 após corrigir inicialização de WebCrypto em cinco testes. Verifica suíte e hashes dos pacotes existentes; não valida novo firmware integrado.
- Seis testes host passaram: arq, lab, piano, som, tela e vivo; execução reproduzível em `python3 scripts/check-activities-host.py`.
- Validador da tabela atual: passou, sem sobreposição e dentro de 16 MB.
- Build ESP-IDF 5.3.1 do laboratório concluído, imagem de 669344 bytes (0xa36a0); resultado registrado no log local `audit-2026-12-21/activities-build.log`.
- GBSP v13: relatório histórico registra smoke e build; não reexecutado nesta campanha.

## Próximos gates

1. Terminar inventário de variantes e arquivos não rastreados; conferir referências remotas atuais antes de publicar.
2. Compilar apps, medir folgas e definir tabela compartilhada e migração sem perda.
3. Integrar entrada e retorno de laboratório, preservando NVS, VFS e seleção OTA.
4. Testar protocolo, persistência, todos os emuladores e perfil nominal GBSP.
5. Produzir imagem sem ROMs, scripts de build, instalação e recuperação com bloqueio de layouts incompatíveis.
6. Publicar na integração quando a autenticação estiver disponível. Terminal sem credenciais; conector GitHub confirmou escrita e publicou validador e correções Node 22.
7. Validação física autorizada: boot, todos os botões, display, áudio, SD, ida/volta entre apps, persistência após desligar, comunicação USB e medições GBSP com múltiplos jogos.

Não existe ainda imagem V1C aprovada para gravação.
