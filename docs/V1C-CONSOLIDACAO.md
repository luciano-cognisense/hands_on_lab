# V1C — candidata integrada, 21/12/2026

## Resultado

Imagem completa compilada com ESP-IDF 5.3.1, sem ROMs, contendo launcher personalizado, retro-core, SNES9x, Gwenesis, GBSP v13 e laboratório independente. Pinagem V1B adotada por instrução do usuário. Não gravada nem validada em hardware.

## Arquitetura

Layout final preserva NVS e VFS completas. Aplicações redistribuídas entre 0x10000 e 0x4b0000; laboratório em ota_5, 0x400000, tamanho 0xb0000. VFS mantém 0x4b0000/0xb50000. Retro-core tem somente 2352 bytes de folga; o empacotador rejeita qualquer excesso. Não usar offsets antigos para atualização individual dos emuladores.

prepare-v1c-update.py monta uma imagem a partir de backup verificado, preservando NVS e VFS byte a byte, substituindo apps/tabela e limpando otadata para iniciar o launcher. Layout antigo incompatível é recusado. Teste offline com dados sintéticos confirmou preservação e recusa de sobrescrita. Ainda falta exercitar com dump real e console.

Menu de opções do RetroGo: Laboratorio. Atalho adicional SELECT+START. No menu do laboratório: soltar as teclas e segurar SELECT+START por 1,5 s para retornar. Dentro de atividade, a combinação retorna primeiro ao menu didático. OTA seleciona a aplicação, seguida de reinício; não há regravação entre aplicativos.

Laboratório abre no menu, sem ativar LED GPIO48 ao entrar. Progresso permanece em hol_activity/done; navegação interna usa RTC. Protocolo HOL/1 e configurações NVS existentes preservados no código. Configuração de atividade via site permanece persistida, mas a entrada integrada prioriza o menu; avaliar esse comportamento no fluxo físico com o manual.

GBSP com perfil performance-v13 e overclock inicial 0, 240 MHz. Frameskip configurável. Não se declara 100% em todos os jogos. Experimentos não aceitos não foram incorporados automaticamente.

## Origem e reprodução

Hands_on_lab base 8c0c286; RetroGo base a9c8fb9b0b4ac4fe55f8f21f1c0f72cb2e953b24, que contém v13 32905962 e defaults 103fb83f. Patch integral das mudanças RetroGo em firmware/v1c/retrogo.patch. Aplicar sobre essa base limpa e executar firmware/v1c/BUILD.sh com ESP-IDF exportado. Instruções e recuperação em firmware/v1c/README.md.

Trabalhos antigos não foram descartados. Diffs de 58 checkouts preservados em audit-2026-12-21/preservation fora do repositório. Revisão integral de todos os experimentos e arquivos não rastreados não foi concluída; a candidata usa a linhagem aceita documentada.

## Validação executada

- Build laboratório e cinco apps RetroGo: concluído.
- Seis testes host: arq, lab, piano, som, tela, vivo: passaram.
- Suíte do manual check-v1b.mjs: passou.
- GBSP test_memory_profile, test_ram_store, test_read_path, test_register_list: passaram; inclui leituras/escritas diferenciais, máscaras de registradores e instrumentação desligada/ligada.
- Tabela CSV: sem sobreposição e dentro de 16 MiB.
- Imagem final: hashes, magic de apps, offsets e limites aprovados por check-v1c-image.py.
- Não executados: boot físico, navegação no aparelho, áudio/display, persistência após desligar, USB real, velocidade GBA e todos os jogos/emuladores.

## Artefato local

`firmware/v1c/dist/v1c.bin`, 16777216 bytes.
SHA256: `d2da6313cdb8d2d2c00bfc05952c03496cf5cd35fcb940e9f5d6506bfa3eb8b2`.

| Componente | Offset | Bytes |
|---|---:|---:|
| bootloader | 0x0 | 20896 |
| partition-table | 0x8000 | 3072 |
| launcher | 0x10000 | 834688 |
| retro-core | 0xe0000 | 849616 |
| snes9x | 0x1b0000 | 615216 |
| gwenesis | 0x250000 | 996624 |
| gbsp | 0x350000 | 669568 |
| laboratory | 0x400000 | 677776 |
| vfs | 0x4b0000 | 11862016 |

## Gate físico e preservação de dados

Não executar idf.py flash do projeto didático: ele sugere ota_0 e não representa o pacote integrado. Usar exclusivamente o fluxo documentado após autorização. Backup completo de 16 MiB, hash e exportação lógica de saves/configurações antes de qualquer migração. v1c-device.py bloqueia gravação sem confirmação explícita e verifica hash; backup e recuperação não foram exercitados no console.

A imagem genérica de instalação nova substitui NVS e VFS. Para console existente, preparar imagem personalizada preservadora a partir de backup atual; recuperação restaura o dump integral antigo. Preservação comprovada offline; não comprovada em hardware. Para finalizar: autorizar bancada, preservar/exportar dados, validar migração, testar ida/volta das aplicações, seis blocos, comunicação, persistência, emuladores e GBSP nominal. Não fazer merge na main antes desses gates.
