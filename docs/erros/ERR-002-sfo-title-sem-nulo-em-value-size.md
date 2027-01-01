---
id: "ERR-002"
title: "TITLE sem terminador nulo dentro de value_size em homebrews reais"
date: "2027-01-01"
status: "resolvido"
evidence: "verificado"
source_refs:
  - repo: "prxshot"
    path: "sfo.c"
  - repo: "prxshot"
    path: "tests/test_sfo.c"
---

# TITLE sem terminador nulo dentro de value_size em homebrews reais

## Sintoma

Ao testar `pbp.c` e `sfo.c` contra os 10 `EBOOT.PBP` reais instalados em um PSP Street (`ms0:/PSP/GAME/`), `ARK_Loader` (`TITLE = "ARK-4 Loader"`, `value_size = 12`, `value_size_with_padding = 128`) e `s9xTYLcm_mod` (`TITLE = "Snes9xTYLcm Mod 180404"`, `value_size = 22`, `value_size_with_padding = 128`) seriam rejeitados por `load_sfo`.

## Causa raiz

`load_sfo` exigia `\0` dentro de `entry->value_size` para todas as chaves `data_type == 2`. Porém, ferramentas de empacotamento PBP (como `pack-pbp`) gravam `TITLE` com `value_size == strlen(title)`, deixando o terminador `\0` apenas dentro de `value_size_with_padding`.

## Correção

- `sfo.c`: em `load_sfo`, para a chave `TITLE`, a busca por `\0` passa a usar `entry->value_size_with_padding` (mantendo `entry->value_size` para as demais chaves string, como `DISC_ID`). Em `read_sfo`, quando `TITLE` não possui `\0` dentro de `value_size`, exige `value_size < 128` e grava `value_size + 1` (aproveitando o buffer zerado) para o `PSCM.DAT` exibido no XMB.
- `tests/test_sfo.c`: adicionados cenários cobrindo `TITLE` sem `\0` em `value_size` (com `\0` no padding), ajuste para `value_size + 1` em `read_sfo` e rejeição quando não há `\0` nem no padding.

## Evidência

- 10/10 `EBOOT.PBP` reais de `D:\PSP\GAME\` passaram em `read_gameid`, `generate_gameid` e `read_sfo`: `ARK_Loader` (`PS8253B053`), `s9xTYLcm_mod` (`PSB0AF616E`), `ShadowGBA` (`PSA8F0650C`) e 7 jogos PS1.
- Suíte host e sanitizers Linux (ASan/UBSan): 11/11 executáveis + `verify_bmp.py` aprovados (`SFO: 19 scenarios passed`).
- Build PSP limpo (`pspdev/pspdev:latest`): zero warnings, zero símbolos indefinidos (`prxshot.prx`, 20370 bytes).
