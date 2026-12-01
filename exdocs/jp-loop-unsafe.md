# `tools/region_loop.py` / `build/_loop.sh` regridem os dados do JP: não rodar sobre o estado commitado

Escrito em 2026-12-01 para quem for investigar (Opus). **Não rode o loop sobre um working tree que importe.**

## O que aconteceu (observado)

- Estado commitado `361b11bf`: 668/783 arquivos em C no JP, `make check-all` e `make REGION=jp check-all` -> 23/23.
- Depois de corrigir `dt_draw_help` (`src/libdeck_tutorial/dt_parts.c`, caixa de ajuda JP 0xBC, igual ao `shop_ui_draw_help`),
  `bash build/_loop.sh` terminou com `all modules MATCH` e **`reused 457 / 783`**.
- O loop copia `config/jp/` e `symbols/jp/` da árvore de trabalho (`~/work/tf`) de volta para o repo (`_loop.sh`, linhas finais):
  ~30 arquivos (`config/jp/*.yaml`, `ranges.json`, `symbols/jp/*.txt`) foram sobrescritos com o resultado regenerado.
- Sincronizar `config/` e `symbols/` para `~/work/tf` **antes** do loop não mudou nada: 457 de novo. Logo não é tabela velha
  na árvore de trabalho; o loop descarta algo que o 668 commitado depende.
- "MATCH" do loop significa só que o binário reconstruído bate. O contador `reused` é que caiu: arquivos foram jogados em
  `config/jp/auto_asm.txt` (a lista de rodada 1 incluía `sc_lists`, `sc_move`, `ds_lists`, `ds_mode`, `ds_move`: `orig 0e2033d0
  rebuilt 0e2033d1`, ou seja um `jal` com alvo 1 palavra adiante, efeito de tamanho de função anterior).

## Hipóteses (inferido, não verificado)

1. O 668 depende de edições `#ifdef REGION_JP` + `config/jp/jp_edit.txt`/`jp_todo.txt` e de nomes `jpaddr:` em `symbols/jp`
   (commit `361b11bf`: "endereço JP de dados por jpaddr: em symbols"). `region_loop.py` regenera `symbols/jp` e `ranges.json`
   sem honrar esses campos, então anchors/ranges de dados saem diferentes e arquivos viram asm.
2. O loop parte de `auto_asm.txt` vazio e reconstrói a lista toda; ela ficou não-monotônica (a rodada 2 reconstruiu 6 módulos).
3. Os `jal` deslocados em 1 palavra sugerem que o `region_map` colocou um símbolo de função um pouco fora, não uma diferença de C.

## Como recuperar o estado bom

- `git stash list`: `loop-clobber+dt_parts fix backup` e `loop run 2 backup` guardam exatamente os arquivos regenerados (457/783),
  caso alguém queira compará-los com o commit (`git diff HEAD stash@{N} -- symbols/jp config/jp`).
- Para medir, use `bash build/_check.sh` (gate limpo: não grava de volta no repo). Esperado: `US 23/23  JP 23/23`.
- Se precisar do contador `reused`, rode o loop numa **cópia** do repo (`rsync` para outro diretório), nunca no checkout
  de trabalho, e compare `ranges.json` com o do commit.

## O que investigar

1. Diff de `ranges.json` e `symbols/jp/*.txt` entre `HEAD` e `stash@{1}`: quais campos (`jpaddr:`, `usrc:`, `jp:small`) o loop perdeu.
2. Se `region_loop.py` deve preservar `jp_edit.txt`/`jp_todo.txt`/`jpaddr:` ou se a regeneração precisa rodar `region_map.py` com
   as mesmas opções do commit `361b11bf`.
3. Tornar o loop não destrutivo: escrever em `build/` e só copiar de volta com flag explícita.

## Regras enquanto isso

- Estado bom = commitado. Antes de qualquer commit que mexa em `config/jp` ou `symbols/jp`, `bash build/_check.sh` -> 23/23 + 23/23.
- Mudanças de C do JP (ex.: `dt_parts`): editar o `.c`, tirar a linha de `config/jp/auto_asm.txt` e checar com
  `REGION=jp python3 tools/check_file.py <m> src/<m>/<f>.c` no `~/work/tf`; não usar o loop.
