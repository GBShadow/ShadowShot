---
id: "ERR-001"
title: "Conflito de tipos em sceKernelQuerySystemCall"
date: "2026-12-30"
status: "resolvido"
evidence: "verificado"
source_refs:
  - repo: "prxshot"
    path: "pspdefs.h"
  - repo: "prxshot"
    path: "pbp.c"
  - repo: "prxshot"
    path: "minIni.c"
  - repo: "prxshot"
    path: "main.c"
verified_at: "2026-12-30"
---

# Falhas de compilação com o PSPSDK atual

O build relatado com `pspdev/pspdev:latest` falhava porque `pspdefs.h` declarava `sceKernelQuerySystemCall` com retorno `unsigned int`, enquanto o PSPSDK atual declara retorno `int` em `pspintrman_kernel.h`. A declaração local não era usada e foi removida.

Após essa correção, o compilador identificou em `pbp.c` dependências sem os cabeçalhos que as declaram e, em `minIni.c`, o uso de `strnicmp` antes de sua declaração. Na ligação, as funções `inline` de `main.c` não tinham definições externas sob C99 e o macro `toupper` exigia `_ctype_`, indisponível na ligação com a libc de kernel. As inclusões e a declaração foram corrigidas, as funções internas passaram a `static inline` e a leitura de booleanos compara diretamente as letras aceitas em maiúsculas e minúsculas.

O comando `make` concluiu com sucesso em `pspdev/pspdev:latest` e gerou `prxshot.prx`. Não foi realizado teste em PSP.
