# Yu-Gi-Oh! GX Tag Force (PSP) — decompilação e port nativo para PC

> Engenharia reversa do jogo *Yu-Gi-Oh! Duel Monsters GX Tag Force* (PSP, Konami 2006) para reconstruir o código-fonte em C como os desenvolvedores o escreveram: a versão japonesa (ULJM-05151) é a base, e as localizações (EUA ULUS-10136, Europa ULES-00600) são deltas sobre ela. A partir dele, um port nativo para PC (Linux/Windows) e, depois, os Tag Force seguintes reusando esta base. Fork pessoal de [thiago-cipitelli/tagforce-decomp](https://github.com/thiago-cipitelli/tagforce-decomp), que fez a maior parte do trabalho até a fase 4 (ferramentas, todo o `.text` em C, matching do US, port); inspirado em [ygo-tf-5-decomp](https://github.com/angelof-exe/ygo-tf-5-decomp).
> **Este resumo é mantido manualmente pelo desenvolvedor. Não edite sem solicitação explícita.**

---

## Produto

### Objetivos

- **Objetivo final:** o jogo rodando nativamente em PC, lendo os assets da ISO original do usuário, sem emulador.
- **Objetivo intermediário:** código C legível e organizado por módulo, com a lógica do jogo (motor de duelo, história, menus) separada da camada de plataforma PSP.
- **Fidelidade ao original:** um só `src/` que gera JP, US e EU byte a byte, escrito como o original: JP como base (`VERSION=jp` é o padrão), nomes originais onde o binário JP os dá (`.symtab` do BOOT, NIDs), os 85 arquivos-fonte do BOOT nos caminhos originais (`.debug`/`.line` do BOOT JP). Onde não há fonte original (funções internas dos gmodules), ficam os nomes do upstream.
- **Reuso entre jogos:** depois do EU, usar esta base para os Tag Force seguintes, um por vez (motor, BOOT/libehsys, formatos e ferramentas de mapeamento entre versões).
- **Matching byte-a-byte** (recompilar e obter binário idêntico) é uma *ferramenta de verificação*, usada onde a fidelidade importa (motor de duelo, parsers de dados). Não é meta global: o código do jogo soma ~5,7 MB de MIPS e matching completo seria trabalho de anos.

**Fora do escopo:** distribuir qualquer asset ou binário do jogo. O repositório contém só ferramentas, código reconstruído e documentação. A ISO é fornecida pelo usuário.

### Como funciona (fluxo do jogo original)

1. O firmware da PSP carrega `PSP_GAME/SYSDIR/BOOT.BIN` (módulo `modehsys`), que é o *runtime* do jogo: inicialização, loop principal, carregador de módulos, VFS, áudio, vídeo.
2. `BOOT.BIN` carrega sob demanda os módulos de `USRDIR/gmodule/*.prx` (title, field, story, shop, deck, duel_eng, duel_draw, duel_mgr etc.). Cada um exporta suas funções por nome através de uma biblioteca PSP (`.lib.ent`).
3. Os dados vêm de arquivos EHP (arquivos-pacote), CIP (imagens de cartas), PMF (vídeo), `psp_snddat.bin` (áudio), scripts de história em `USRDIR/script/` e banco de cartas em `USRDIR/duelsys/cardinfo_*.ehp`.
4. Um duelo roda em `libduel_eng` (regras e estado) com renderização em `libduel_draw` e orquestração em `libduel_mgr`.

### Como vai funcionar (o port)

```
código do jogo (C portável, reconstruído)
      ├── platform/psp  → chamadas sce* originais  (build PSP, roda no PPSSPP: prova de fidelidade)
      └── platform/pc   → SDL2 + OpenGL + stdio    (build PC: o objetivo)
assets: lidos direto da ISO extraída pelo usuário
```

---

## Plano do projeto — fases

Cada fase tem um *entregável verificável*. Não avance de fase sem o entregável.

| # | Fase | Entregável | Estado |
|---|---|---|---|
| 0 | Infraestrutura de análise | ISO extraída, PRX convertidos em ELF estático, REA+Ghidra abrindo `BOOT.elf` | **concluída** (2026-10-16) |
| 1 | Mapa do binário | `docs/architecture.md`, `docs/gmodules.md`, `symbols/*.txt` | **concluída** (2026-10-16): init, VFS, cenas, modmgr, gráficos; 680/680 funções da libehsys usadas por gmodules nomeadas (a maioria `inferred`, 30 com `[?]`); 66 globais do BOOT nomeadas; 22 gmodules classificados (cena / biblioteca de sub-tela importada por NID / biblioteca importada) com entrada, máquina de estados e dados. Pendente para fases seguintes: structs de estado por gmodule, 460 exports da libehsys que nenhum gmodule chama |
| 2 | Formatos de dados | `tools/` lendo EHP, CIP, cardinfo, scripts, snd; `docs/formats.md` | **em andamento**: EHP, GIM, CIP/CPM e banco de cartas prontos e validados; faltam snd, scripts de história, ehf, efs, ydc |
| 3 | Build reproduzível (matching) | `splat` + mwccpsp via wibo + Makefile; `libhtml_view` (21 KB) 100% matching como prova de pipeline | **concluída** (2026-10-16): `make MODULE=libhtml_view check` → MATCH; compilador = mwccpsp 3.0.1 build 219, `-O4,p -sdatathreshold 0`; pipeline estendido a todos os 23 módulos (`make check-all` → MATCH); ver `docs/build.md` |
| 4 | Decompilação do código do jogo | `src/<módulo>/*.c` funcionalmente equivalentes, com matching nas partes críticas | **em andamento** (início 2026-10-16): BOOT com todo o `.text` em C (hoje nos 85 arquivos originais mais o SDK, ver 4b; runtime, VFS, cenas, som, gráficos, EHF, rede, save; o SDK compilado com GCC — libgu, newlib, libgcc, libvfpu, libccc, libfpu, libdeflt, libsas/libwave — como funções `asm` do mwcc com C portável sob `#else`; faltam as funções em `@asm`); libduel_eng com todo o `.text` em C (2026-10-30: 196 arquivos, 3008 batendo e 415 em asm; regras, efeitos de cartas, IA, apresentação); liblabo, libpassword, libtutoriallist e libduelrecord inteiros em C (93/99 funções batendo), libhtml_view com 14/16; libtitle com todo o `.text` em C (30 arquivos, 381 funções batendo e 53 em asm); libfield com todo o `.text` em C (2026-10-28: 44 arquivos, 556 funções batendo e 91 em asm); libstory com todo o `.text` em C (2026-10-28: 27 arquivos, 643 batendo e 33 em asm); libduel_draw com todo o `.text` em C (2026-10-30: 125 arquivos, 1306 batendo e 284 em asm); libcardalbum, libconv_machine, libduelrecord e libtutoriallist com 1 função em asm cada; imports de variável do BOOT (`.sceVstub`) definidos em 0 pelo `fix_ld`; `make check-all` → MATCH. Com isso todo o `.text` de todos os módulos está em C; o que falta são as funções em `@asm`. As of 2026-12-21, 20 functions remain in `@asm` (US): BOOT 11 (all SDK), `libduel_eng` 5, `libduel_draw` 3, `libstory` 1; the non-SDK ones are all in `docs/matching_skip.tsv`, so `docs/matching_queue.tsv` is empty. Lista por arquivo e números do ByteMatch em [`docs/progress.md`](docs/progress.md); próxima etapa (matching das funções em `@asm`) em [`docs/matching.md`](docs/matching.md) |
| 4a | JP como base, versões | `make VERSION=jp\|us\|eu`; JP padrão; diferenças como deltas sobre o JP; nomes originais | **concluída** (2026-12-01): `include/version.h` (`VERSION_JP 0 < VERSION_US 1 < VERSION_EU 2`, forçado com `-DVERSION=VERSION_<V> -include version.h`); `#if VERSION == VERSION_JP` / `#if VERSION >= VERSION_US`, `VER(jp, us)`, `FXID` na numeração JP; layout `symbols/<v>`, `config/<v>`, `build/<v>/elf`; 2.083 nomes originais do BOOT aplicados (`symbols/jp/BOOT.names.tsv`, `tools/jp_rename.py`); `make VERSION=us check-all` e `make VERSION=jp check-all` 23/23. JP: 791 de 799 arquivos de `src/` compilados como C (`config/jp/ranges.json`); os outros 8 (libgu e crt0) ainda em asm no JP |
| 4b | Árvore original do BOOT | `src/BOOT/<caminho original>.c` para os 85 arquivos do BOOT JP | **concluída** (2026-12-01): 85/85, cada um com exatamente as suas funções (`common/ehsys/ehgim.c`, `src/main/ygsys.c`, ...); o SDK sem informação de depuração fica no topo de `src/BOOT/`. Achado: 4 definições K&R no original (`Sndi_GetPlayerIndex`, `YgSys_UpdateTrunk`, `YgSys_SetMarkNormal`, `YgSys_SetCardInDeck`). Método em `docs/build.md`, "Arquivos originais do BOOT" |
| 4c | EU (ULES-00600) | `make VERSION=eu check-all` 23/23 | **em andamento**: all-asm baseline done (2026-12-01): `symbols/eu` and `config/eu` generated by `region_gen.py --asm-only`, `make VERSION=eu check-all` 23/23; per-module flags done (`config/eu/flags.json`, `tools/version.py` `opt_flags` with per-file overrides: `-O4,s` for BOOT, `libduel_eng`, `libduel_draw`, `libduel_mgr`, `libdeck_swap`, `-O4,p` elsewhere); ISO in `build/eu`, EU vs US map in `exdocs/eu-map.md`; C files for EU (2026-12-02): 17 smaller gmodules done in four batches, plus `libfield` (36/44 files), then 15 files with one differing function each, then 9 more (libdeck, libfield, libtitle, liblimitlist, libduelrecord), 16 more leftover files and 5 heavy menu and free-duel title files, `libtitle/t_lang` and the last two `libfield` files (44/44) (2026-12-02), then `libduel_mgr` (5/5, 2026-12-03), 253/253 files in C counting `libdeck_swap` (2026-12-03), `libduel_draw` 109/125 (2026-12-05), leftovers in `config/eu/eu_todo.txt`, quirks in `exdocs/eu-map.md`; `libduel_eng` 117/196 (2026-12-06); medium-tier pass (2026-12-14): BOOT 180/225, `libduel_draw` 112/125, `libduel_eng` 138/196 (EU-only text helpers `duel_wcpy_nocolor`/`duel_dialog_plain`); expensive-file pass (2026-12-14): `libduel_eng` 146/196 (index-for-pointer, hoisting and `int` loop-counter spellings, see `exdocs/eu-map.md`); remaining: the rest of `libduel_eng`, `libduel_draw` and BOOT, list by cost in `exdocs/eu-nonc-by-cost.md` |
| 4d | Tag Force seguintes | um jogo por vez sobre esta base | a fazer (checar compilador de cada jogo antes; comparar com ygo-tf-5-decomp no TF5) |
| 5 | Camada de plataforma | `platform/psp` e `platform/pc` com a mesma API; jogo compila nos dois alvos | a fazer |
| 6 | Port PC jogável | Menu → história → duelo completo rodando em PC com assets da ISO | a fazer |
| 7 | Paridade e polimento | Vídeo PMF, áudio Atrac3+, save compatível, resolução/aspect, input | a fazer |

### Fase 1 — Mapa do binário

Perguntas a responder, nessa ordem, cada uma com Evidence ID do REA citado em `docs/architecture.md`:

1. `module_start` do BOOT (`0x08804000`): threads criadas, ordem de init (sceGu, sceAudio, sceCtrl, VFS).
2. Loop principal e máquina de estados de telas (título → campo → duelo).
3. Carregador de gmodules: como resolve `disc0:/PSP_GAME/USRDIR/gmodule/`, `sceKernelLoadModule`, e a tabela de funções exportadas que o BOOT chama.
4. VFS e parser EHP: função que abre `*.ehp`, estrutura do header (`EHP\x03`, count, tabela nome→offset).
5. Importações sce* usadas por módulo (`.lib.stub`): essa lista **é** a API que `platform/` precisa cobrir.
6. Por gmodule: ponto de entrada exportado, estruturas principais, dependências entre gmodules.

Saída: `symbols/<módulo>.txt` no formato splat (`nome = 0xADDR; // tipo:func`), porque a sessão Ghidra do REA é efêmera e os nomes dados por `annotate_native_function` **se perdem ao fechar**. O arquivo de símbolos é a fonte de verdade.

### Fase 2 — Formatos de dados

Ordem: EHP (tudo depende dele) → cardinfo (banco de cartas, necessário para o motor) → CIP (imagens) → scripts de história → `psp_snddat.bin` → PMF (só no port; usa ffmpeg).
Ponto de partida: o repositório do TF5 já tem extrator EHP; o header aqui é o mesmo (`EHP\x03`). Confirmar antes de reescrever.

### Fase 3 — Build reproduzível

- Compilador: `MW MIPS C Compiler (2.4.1.01)` (seção `.comment`). Procurar `mwccpsp` 2.4.1 na coleção de compiladores do decomp.me; rodar via `wibo`. Flags prováveis: `-O4,p` ou `-O4,s`; descobrir comparando uma função pequena no decomp.me.
- `splat` com target PSP gera `asm/` e linker script a partir de `build/<v>/elf/<módulo>.elf`; `make` reconstrói e compara SHA1 com o ELF convertido (não com o PRX: a relocação já foi aplicada, então comparar contra `build/<v>/elf/*.elf`).
- Prova de pipeline: `libhtml_view` (menor gmodule). Só depois disso vale decompilar em volume.

### Fase 4 — Ordem de decompilação

1. `BOOT` (runtime, ~437 KB de `.text`): sem ele nada carrega.
2. `libduel_eng` (1,5 MB): coração do jogo, matching desejável nas regras.
3. `libduel_mgr`, `libduel_draw`.
4. `libfield`, `libstory` (mundo e história).
5. `libtitle`, `libdeck*`, `libshop`, `libselect_card`, demais menus.

### Fase 5 e 6 — Plataforma e port

- API mínima de `platform/`: janela/frame, submissão de display list (substitui sceGu), textura, áudio PCM streaming, input, arquivos, thread/timer, save.
- O build PSP (`platform/psp`) continua existindo e rodando no PPSSPP: é o teste de regressão de que o C reconstruído se comporta como o original.
- Build PC com CMake, SDL2 e OpenGL 3.3. Vídeo e Atrac3+ via ffmpeg (libavcodec suporta `atrac3p`).

---

## Tecnologias

- **Python 3 (pyenv):** todas as ferramentas em `tools/`. Só stdlib + `pycdlib` (extração de ISO).
- **Ghidra 12.1.3 + ghidra-allegrex v21.4:** análise estática. Instalado em `~/opt/ghidra_12.1.3_PUBLIC`, extensão em `Ghidra/Extensions/ghidra-allegrex`.
- **REA (rea-agents 6.5.0, MCP):** interface do agente para o Ghidra. Registrado em `~/.claude.json` com `GHIDRA_INSTALL_DIR` e `JAVA_HOME` (JDK 21 via sdkman). Hopper está instalado mas **não suporta MIPS**; não usar.
- **splat64 0.50.1 + spimdisasm + rabbitizer** no venv `.venv`; **wibo 1.1.0 + mwccpsp 3.0.1 build 219** em `tools/ext/` (gitignored); **pspdev v20261001** (`psp-as`, `psp-ld`) em `~/opt/pspdev`. Pipeline em `docs/build.md`: `make MODULE=<m> check`, `make check-all`. Flags do compilador: `-O4,p -sdatathreshold 0 -i include`.
- **PPSSPP:** executar e depurar o original e o build PSP (ainda não instalado).
- **SDL2, OpenGL, ffmpeg, CMake:** port PC (fase 5+).

**Serviços externos:** nenhum. decomp.me é usado manualmente para testar flags de compilador.

### Setup de Desenvolvimento

- **Pré-requisitos:** Python 3, `pip install pycdlib`, JDK 21, Ghidra 12.1.3 com ghidra-allegrex, as ISOs em `ISO/` (gitignored).
- **Extrair e converter** (uma vez por versão, `v` = `jp`, `us`, `eu`):
  ```sh
  python3 tools/extract_iso.py "ISO/<iso da versão>" build/$v/extracted
  mkdir -p build/$v/elf
  python3 tools/prx2elf.py build/$v/extracted/PSP_GAME/SYSDIR/BOOT.BIN build/$v/elf/BOOT.elf
  for p in build/$v/extracted/PSP_GAME/USRDIR/gmodule/*.prx; do python3 tools/prx2elf.py "$p" "build/$v/elf/$(basename "$p" .prx).elf"; done
  ```
- **Onde rodar o build:** no WSL (distro Debian com glibc >= 2.38, por causa do pspdev), numa cópia sincronizada do repositório (`~/work/tf`); compilar direto em `/mnt/w` falha. Gate: `bash build/_check.sh us jp` e `bash build/_checkall.sh us jp` (scripts locais, gitignored). Nunca rodar `tools/region_loop.py` no checkout real: ele regenera `config/jp` e `symbols/jp` e perde qualificações feitas à mão.
- **Analisar via REA:** `open_binary` com `path` absoluto de `build/<v>/elf/<módulo>.elf` e `provider_id: "ghidra"`. A primeira abertura de cada binário roda a auto-análise do Ghidra (1 a 3 min). Fechar com `close_binary` ao trocar de módulo.
- **Testes:** cada ferramenta em `tools/` tem um sanity check executável; `prx2elf.py` é validado por: todos os `j/jal` do BOOT caírem dentro de `.text`, entry `0x08804000` começando com prólogo, e Ghidra reconhecendo ~1900 funções.
- **Build (matching):** `make VERSION=<v> MODULE=BOOT check` (split → assemble/compile → link → compara seções com `build/<v>/elf/<m>.elf`; sem `VERSION` é `jp`). Arquivo inteiro: `VERSION=<v> tools/check_file.py <m> src/<m>/x.c`; função isolada: `tools/mwcc_check.py src/<m>/x.c func <m> 0xADDR`; variantes de fonte em massa: `tools/perm_decls.py`. Convenção dos `.c`: cabeçalho `// @range`, `// @data`, `// @rodata`, `// @bss`, `// @asm`, `// @gcc` com endereços US; funções e globais nomeados em `symbols/us/<m>.txt` com `matched src/...` (ver `docs/build.md`, seções "Versões do jogo" e "O que o mwccpsp faz com o fonte"). As ferramentas do fluxo de matching e do port seguem a tabela US (`VERSION=us` por padrão).

---

## Arquitetura

### Estrutura de Módulos / Pacotes

| Caminho | Responsabilidade |
|---|---|
| `tools/extract_iso.py` | Extrai a ISO (pycdlib) para `extracted/`. |
| `tools/prx2elf.py` | Aplica relocações PRX na base `0x08804000`, converte em `ET_EXEC`, anexa `.MIPS.abiflags`, resolve entry (module_start ou início de `.text`), corrige tamanho do `.bss`. Exigido pelo perfil PSP do REA. |
| `tools/ghidra/ExportDecomp.java` | Headless Ghidra: aplica `symbols/<m>.txt` (cria funções que faltam), exporta C decompilado de todas as funções em `build/decomp/<m>/*.c` + `index.tsv` (endereço, nome, tamanho, callees, callers, strings). Leitura em massa: `grep` no índice. |
| `tools/nids.py`, `tools/psp_nids.txt` | Gera a tabela (lib, NID, nome) a partir dos stubs do pspsdk; o `make verify` passa a tabela ao `link_map`, que nomeia os imports `sce*` dos gmodules. |
| `tools/link_map.py` | Resolve os stubs de import de cada gmodule para funções do BOOT (`libehsys`) por NID e regenera a parte gerada de `symbols/<gmodule>.txt`. Rodar após nomear funções do BOOT. |
| `tools/rea_seeds.py` | Gera `build/rea_seeds.tsv` (linhas `seed` dos símbolos) para `REA_GHIDRA_SEED_FILE`. |
| `tools/ehp.py`, `tools/gim.py` | Extrai pacotes EHP; decodifica texturas GIM para PNG. |
| `build/` (gitignored) | ELFs convertidos, decompilação exportada, dados extraídos de EHP, saída do build. |
| `extracted/` (gitignored) | Conteúdo da ISO. |
| `docs/` | `architecture.md` (mapa do binário), `formats.md` (formatos de dados). |
| `symbols/<v>/` | Nomes de funções/dados por módulo e versão, formato splat. `symbols/us/` é a tabela mantida à mão (fonte de verdade de nomenclatura e das marcas `matched`); `symbols/jp/` é gerada dela por `tools/region_gen.py` e traz os dados do BOOT JP (`BOOT.names.tsv`, `BOOT.files.tsv`, `gmodule_names.tsv`, `rename_exclude.txt`). Em `symbols/<v>/<gmodule>.txt`, só edite acima do marcador `// --- generated imports below`. |
| `src/<módulo>/` | C reconstruído. No BOOT, a árvore original (`src/BOOT/common/ehsys/ehfile.c`, `src/BOOT/src/main/ygsys.c`, `src/BOOT/cwfiles/...`); o SDK sem informação de depuração (libgu, newlib, libgcc, VFPU, ccc...) no topo de `src/BOOT/`. Nos gmodules, um arquivo por subsistema. O id de um arquivo é o caminho sob `src/<m>/` sem `.c` (`tools/srcfiles.py`). Cada arquivo cobre uma faixa contígua de código (`@range`). |
| `include/version.h`, `include/region.h`, `tools/version.py` | Versões do jogo: `VERSION_JP/US/EU`, caminhos por versão, flags do compilador; constantes que mudam por versão (`VER`, `FXID`, ...). |
| `tools/region_map.py`, `tools/region_gen.py`, `tools/region_srcs.py`, `tools/jp_names.py`, `tools/jp_rename.py`, `tools/jp_diff.py`, `config/jp/ranges.json`, `config/jp/jp_edit.txt`, `config/jp/jp_todo.txt` | Versões derivadas: mapa de funções US → outra versão, tabelas `symbols/<v>` e `ranges.json` (quais arquivos compilam como C ali, endereços dos marcadores), nomes originais do BOOT JP, diferenças por arquivo. `region_loop.py` existe mas não deve rodar no checkout real. |
| `tools/cmerge.py`, `tools/recut_book.py`, `tools/srcfiles.py` | Recorte de arquivos nossos nos arquivos originais: monta um arquivo a partir de pedaços (preâmbulos sem duplicatas, `:nodata`), reatribui símbolos/`ranges.json`/progresso, lista os arquivos de um módulo com subpastas. |
| `exdocs/` | Notas de trabalho deste fork (JP, EU, nomes, viabilidade), datadas; não são documentação viva. |
| `include/` | `psp.h` (sce*), `libc.h` (MSL), um header por subsistema (`ehfile.h`). |
| `tools/splat_config.py`, `tools/splat_symbols.py`, `tools/fix_ld.py`, `tools/fix_asm.py` | Geração da config do splat a partir do ELF, símbolos em formato estrito, correções do linker script e do asm (ver `docs/build.md`). |
| `tools/mwcc.sh`, `tools/mwcc_check.py`, `tools/check_file.py`, `tools/perm_decls.py`, `tools/compare_sections.py`, `tools/diff_words.py` | Compilador original via wibo e verificação de matching por função, por arquivo, por seção. |
| `docs/matching.md`, `tools/asm_queue.py`, `tools/asm_try.sh`, `tools/perm_stmts.py`, `docs/matching_queue.tsv`, `docs/matching_skip.tsv` | Etapa de matching das funções em `@asm` (todo o `.text` já está em C): instruções por sessão, fila priorizada (fuzzy alto e função pequena primeiro), teste de uma função só com a saída das palavras diferentes, permutação da ordem das instruções, lista de não-corrigíveis. **Comece por `docs/matching.md`.** |
| `tools/list_funcs.py`, `tools/decomp_view.py`, `tools/func_asm.sh`, `tools/raw_asm.sh`, `tools/func_diff.sh`, `tools/sym_update.py`, `tools/perm_locals.py` | Fluxo de decompilação (todos com `MODULE=<m>`): funções sem C e maiores trechos (`--gaps`), pseudocódigo do Ghidra com nomes, asm de uma função, disassembly do ELF original, diff lado a lado original/compilado, nomes em lote em `symbols/`, permutação das declarações locais de uma função. `make MODULE=<m> verify` é o gate antes do commit (config, split, check, link_map, check-all → `ALL MATCH`). |
| `README.md`, `CONTRIBUTING.md`, `LICENSE`, `docs/progress.md` | Entrada para colaboradores (em inglês), licença GPL-3.0, progresso por arquivo. |
| `tools/setup_toolchain.sh`, `requirements.txt` | Baixa wibo, mwccpsp 219, objdiff-cli (`tools/ext/`) e pspdev (`~/opt/pspdev`) e cria o `.venv`. |
| `platform/` (a criar) | `psp/` e `pc/` implementando a mesma API. |
| `config/<v>/` | Configs do splat por módulo e versão, geradas por `VERSION=<v> tools/splat_config.py` (regenerar ao criar/alterar marcadores). |

### Fatos do binário (não reinvestigar)

- `BOOT.BIN` e `gmodule/*.prx`: ELF PSP relocável (`e_type 0xffa0`), **sem criptografia**. `USRDIR/module/*.prx` são libs Sony com header `~SCE`, criptografadas: ignorar, o port as substitui.
- Um único segmento LOAD por módulo; relocações só dos tipos R_MIPS_32, R_MIPS_26, HI16, LO16; dados das seções começam no offset `0x60` do arquivo.
- `e_flags = 0x10a23001` (MIPS II, Allegrex, EABI32, noreorder). Nenhum módulo traz `.MIPS.abiflags`; o conversor adiciona.
- gmodules não têm `module_start` (entry 0 é correto): exportam `module_info` (NID `0xF01D73A7`) e uma biblioteca nomeada com as funções do módulo.
- Tamanhos: BOOT `.text` 437 KB, `.data` 516 KB; `libduel_eng.prx` 1,5 MB; `libduel_draw.prx` 644 KB; total gmodule ≈ 4,1 MB.
- Compilador: Metrowerks `MW MIPS C Compiler (2.4.1.01)` em todos os módulos e nas três versões. JP e US: `-O4,p`. EU: BOOT, `libduel_eng`, `libduel_draw` (e parte de `libdeck_swap`) com `-O4,s` (`exdocs/eu-map.md`).
- O BOOT JP é o único binário com `.symtab` (2.184 funções nomeadas) e `.debug`/`.line` (85 arquivos-fonte em `D:\psp_yugi_JP\`, em ordem de link): fonte dos nomes e da árvore de arquivos. Os gmodules não têm nada disso.
- O ID de produto adhoc (`net_product`) é `"ULJM05151"` também no US.

### Padrão de trabalho com o REA

```
open_binary(build/<v>/elf/X.elf, ghidra)
  → binary_overview                 inventário (segmentos, nº de funções, strings)
  → search_strings / xrefs          achar pontos de entrada por string ("fatal error", caminhos disc0:/)
  → analyze_function / batch_decompile   pseudocódigo + chamadas + referências
  → annotate_native_function        nomear na sessão (efêmero!)
  → anotar em symbols/us/X.txt e docs/  persistência real
  → verify_reconstruction           comparar C reconstruído com o original (fase 4)
close_binary
```

Regras:
- Toda afirmação em `docs/` sobre comportamento do jogo cita o Evidence ID do REA ou o endereço + instrução. Pseudocódigo não é prova de semântica de VFPU: o ghidra-allegrex não modela prefixos VFPU por completo; em código vetorial, ler o assembly.
- Distinguir sempre *observado* (no binário), *inferido* e *desconhecido*. Dúvidas abertas vão para `docs/unknowns.md`.

### Decisões Técnicas Chave

- **Decomp funcional primeiro, matching onde importa:** o objetivo é o port; matching é verificação. Alternativa descartada: matching 100% antes de portar (TF5 tem 15 funções após muito trabalho).
- **Converter PRX em ELF estático em vez de ensinar relocação às ferramentas:** o kernel da PSP faz exatamente isso ao carregar; um script de 100 linhas destrava REA, Ghidra e splat de uma vez. Base `0x08804000` é o endereço padrão de carga de user modules.
- **Comparar builds contra `build/<v>/elf/*.elf`, não contra o PRX:** depois da relocação os bytes de `.text` mudam; o alvo do matching é o ELF relocado.
- **JP é a base, as localizações são deltas:** o JP é o original; `VERSION_JP < VERSION_US < VERSION_EU` em ordem de lançamento, `#if VERSION >= VERSION_US` para o que as localizadas mudaram. Alternativa descartada: US como base com `#ifdef REGION_JP` (a forma do upstream até 2026-11-30).
- **Seguir a estrutura original onde ela é conhecida:** nomes do `.symtab` JP e arquivos do `.debug` JP no BOOT, mesmo quando isso exige unificar tipos que arquivos nossos declaravam diferente. Cada passo mantém as duas versões byte a byte (gate nas duas antes de cada commit).
- **Fork, não upstream:** a reorganização (nomes, árvore, VERSION) diverge do upstream; correções de lá entram à mão.
- **Símbolos no repo, não no Ghidra:** sessões REA/Ghidra são efêmeras. `symbols/*.txt` é o que sobrevive e o que o splat consome.
- **Camada de plataforma dupla (psp + pc):** manter o build PSP rodando no PPSSPP é o único teste de regressão fiel da lógica reconstruída.
- **Nada do jogo no repositório:** ISO, extração e binários gerados são gitignored. O usuário fornece a própria cópia.

### Integrações Externas

Nenhuma em runtime. Ferramentas externas: REA (MCP local), Ghidra (headless, disparado pelo REA), decomp.me (manual, navegador).

---

## Convenções para agentes

- Idioma: commits, documentação nova e comentários em inglês (en-US), como o código. Documentos antigos em pt-BR (`docs/`, `exdocs/`, este arquivo) podem ser traduzidos aos poucos; ao editar um trecho, prefira escrevê-lo em inglês.
- Ao fechar um arquivo `src/`, acrescentar a linha dele em `docs/progress.md` (faixa, batendo, asm, conteúdo) e rodar `make VERSION=us MODULE=<m> verify` e o gate das duas versões (`make VERSION=us check-all`, `make VERSION=jp check-all`) antes do commit.
- Diferenças entre versões vão como deltas sobre o código JP (`#if VERSION ...`, `VER(jp, us)`); nunca `REGION_JP`. Mudança em arquivo com entrada em `config/jp/jp_edit.txt` exige o check JP desse arquivo (`VERSION=jp tools/check_file.py`).
- Antes de decompilar uma função, verificar se já existe em `symbols/` ou `src/`. Antes de escrever um parser, verificar se o repositório do TF5 já tem um equivalente.
- Ferramentas em Python só com stdlib (exceção: `pycdlib`). Sem frameworks.
- Cada ferramenta nova em `tools/` traz um sanity check mínimo executável.
- Commits pequenos por fase/entregável. Nunca commitar `build/`, `extracted/` ou `*.iso`.
- Ao concluir uma fase ou mudar uma decisão desta lista, atualizar este arquivo (tabela de fases e seção de decisões).
