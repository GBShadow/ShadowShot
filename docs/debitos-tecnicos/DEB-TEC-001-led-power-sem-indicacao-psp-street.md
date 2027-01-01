---
id: "DEB-TEC-001"
title: "Feedback visual via LED Power sem indicação no PSP Street"
date: "2027-01-01"
status: "aberto"
severity: "media"
evidence: "verificado"
source_refs:
  - repo: "prxshot"
    path: "main.c"
  - repo: "prxshot"
    path: ".specs/features/melhorias-v060/validation.md"
---

# Feedback visual via LED Power sem indicação no PSP Street

## Descrição

Durante a validação física da `melhorias-v060` em um **PSP Street / E1000 (`model=8`)**, firmware `6.60`, ARK-4, com `LedFeedback = 1` em `prxshot.ini`, as capturas foram concluídas normalmente (`XMB`, `PS9450B3D2`, `PSA8F0650C`), porém **não houve indicação visual visível no LED Power**.

## Contexto técnico

- A implementação em `main.c` (`pulse_led`) usa `sceSysconCtrlLED(SCE_LED_POWER, LED_OFF / LED_ON)` com `sceKernelDelayThread(100000)`, ignorando retornos negativos para não interromper a captura.
- Como o retorno de `sceSysconCtrlLED` é descartado sem log diagnóstico, não há evidência no `D:\prxshot.log` confirmando se a chamada retornou erro, se foi sobrescrita pelo próprio syscon/firmware ou se `SCE_LED_POWER` se comporta de forma diferente no PSP Street (`model=8`).

## Impacto

- As capturas BMP/PNG e os logs (`DebugLog = 1`) funcionam normalmente, mas o usuário do PSP Street não recebe confirmação visual no LED de sucesso ou erro.

## Direção futura

- Registrar o código de retorno de `sceSysconCtrlLED` quando `DebugLog = 1`.
- Avaliar se o controle de LED do Memory Stick ou uma duração maior de pulso funciona no `model=8` (e validar também em PSP 1000/2000/3000/Go).
