---
id: "DEB-TEC-002"
title: "Retentativas de criação de PSCM.DAT quando o arquivo já existe (0x80010011)"
date: "2027-01-01"
status: "aberto"
severity: "baixa"
evidence: "verificado"
source_refs:
  - repo: "prxshot"
    path: "pbp.c"
  - repo: "prxshot"
    path: "main.c"
---

# Retentativas de criação de PSCM.DAT quando o arquivo já existe (0x80010011)

## Descrição

No teste físico com `DebugLog = 1` no PSP Street após reiniciar o VSH com `ms0:/PSP/SCREENSHOT/XMB/PSCM.DAT` já existente, cada nova captura no XMB disparou `pbp_thread` e registrou:

```text
Trying to open ms0:/PSP/SCREENSHOT/XMB/PSCM.DAT
Failed to create ms0:/PSP/SCREENSHOT/XMB/PSCM.DAT: 80010011
```

## Contexto técnico

- `write_pbp` abre `PSCM.DAT` com `PSP_O_CREAT | PSP_O_EXCL`, preservando corretamente o arquivo existente e retornando `-1` em `EEXIST` (`0x80010011`).
- Em `check_pbp_thread`, qualquer `info.exitStatus < 0` zera `*pbp_created = 0`, fazendo a captura seguinte tentar criar `PSCM.DAT` novamente.

## Impacto

- Nenhum arquivo é sobrescrito ou corrompido; porém há criação/execução desnecessária da thread `pbp_thread` e ruído no log quando `DebugLog = 1`.

## Direção futura

- Retornar código específico (ou `0`) quando `PSCM.DAT` já existir (`0x80010011`), evitando retentativas desnecessárias até o diretório mudar ou ser recriado.
