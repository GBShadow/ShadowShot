# Especificação: melhorias e funcionalidades v0.6.0 do ShadowShot

## Problem Statement

Após a `v0.5.0`, o ShadowShot está confiável e validado no PSP Street (`model=8`, FW `6.60`, ARK-4), porém o usuário não recebe feedback visual imediato ao capturar ou falhar, precisa recompilar o plugin para ativar logs de diagnóstico, não consegue usar timestamp nos nomes de arquivo e enfrenta bloqueio permanente de `PSCM.DAT` caso `sceKernelReferThreadStatus` retorne thread inexistente. Além disso, o formato BMP 24-bit ocupa 391 KB por captura e o repositório ainda possui pequenos débitos de cobertura ponta a ponta de `ERR-002`, warnings no host 64-bit e aviso de Node.js 20 no CI.

## Goals

- Dar sinalização física discreta e imediata de sucesso/erro na captura via LED, sem alterar o framebuffer do jogo.
- Permitir diagnóstico em runtime via `prxshot.ini` (`DebugLog = 0/1`) e recuperação segura quando a thread `pbp_thread` deixar de existir (`SCE_KERNEL_ERROR_UNKNOWN_THID`).
- Permitir nomes de captura com data/hora (`%t`) e oferecer opção de captura comprimida em PNG (mantendo BMP como padrão).
- Eliminar os débitos remanescentes de testes, warnings host 64-bit e CI.

## Out of Scope

| Item | Motivo |
| --- | --- |
| Encoder JPEG com DCT/huffman completo | Complexidade desproporcional em kernel mode sem necessidade imediata; PNG cobre redução de tamanho sem perdas. |
| Overlay gráfico no framebuffer do jogo | Arrisca corrupção visual e incompatibilidade com modos de renderização; o LED fornece sinalização não intrusiva. |
| Alteração do esquema padrão de pastas (`/PSP/SCREENSHOT/<GAME_ID>/`) | Preservar compatibilidade com diretórios já criados na `v0.5.0`. |
| Mudança do `ScreenshotKey` padrão do repositório (`0x800000`) | Preservar compatibilidade com `readme.txt` e usuários de PSP 1000/2000/3000/Go. |

---

## Assumptions & Open Questions

| Assumption / decision | Chosen default | Rationale | Confirmed? |
| --- | --- | --- | --- |
| Feedback visual | Pulsar `SCE_LED_POWER` (`sceSysconCtrlLED`) com `LedFeedback = 1` padrão (configurável `0/1` em `prxshot.ini`) | Única constante oficial em `pspsyscon.h`; funciona sem tocar no framebuffer e pode ser desativada pelo usuário. | Não |
| Duração do pulso de LED | 1 pulso curto (100 ms apagado / ligado) em sucesso; 3 pulsos curtos em erro de captura ou falha de log | Diferencia claramente sucesso de falha sem travar o loop de captura nem deixar o LED desligado permanentemente. | Não |
| Controle de `DebugLog` | Chave `DebugLog = 0` em `prxshot.ini` controla emissão de `kprintf` em runtime quando habilitada (e `kprintf` passa a gravar em buffer fixo com fallback `ef0:`/`ms0:`) | Evita recompilar o `.prx` para diagnosticar falhas no PSP sem penalizar performance/espaço quando `DebugLog = 0`. | Não |
| Formato padrão e PNG | `ScreenshotFormat = BMP` por padrão; `PNG` opcional (P3) usando compressão leve ou stored DEFLATE válido (sem dependências externas) | Preserva compatibilidade total com `v0.5.0` e permite validar viabilidade de tamanho/tempo no PSP antes de compressão mais pesada. | Não |
| Placeholder de timestamp | `%t` expande para `AAAAMMDD_HHMMSS` via `sceRtcGetCurrentClockLocalTime`; se o RTC falhar, recai no contador sequencial `%04d` | Mantém `ScreenshotName` simples e determinístico; evita falha de captura se o relógio retornar erro. | Não |
| Versão alvo | `v0.6.0` (SemVer minor, retrocompatível) | Novas opções são aditivas e mantêm os padrões da `v0.5.0`. | Não |

**Open questions:** none - todas as decisões pendentes estão registradas como hipóteses acima para confirmação antes do Design/Execução.

---

## User Stories

### P1: Feedback visual por LED na captura

**User Story**: Como usuário de PSP, quero receber um sinal visual discreto no LED ao capturar uma tela para saber se a captura funcionou ou falhou sem precisar abrir o cartão no PC.

**Why P1**: Resolve diretamente a lacuna de sinalização visível da `v0.5.0` (inclusive quando `ms0:` e `ef0:` estão indisponíveis para log).

**Acceptance Criteria**

1. WHERE `LedFeedback` estiver habilitado (`1`), WHEN uma captura terminar com sucesso (`0`) THEN o plugin SHALL emitir 1 pulso no `SCE_LED_POWER` e restaurá-lo para `LED_ON`. (V060-01)
2. WHERE `LedFeedback` estiver habilitado (`1`), IF uma captura falhar (`< 0`) ou a gravação do log de falha retornar `< 0` THEN o plugin SHALL emitir 3 pulsos no `SCE_LED_POWER` e restaurá-lo para `LED_ON`. (V060-02)
3. WHERE `LedFeedback` for `0` em `prxshot.ini`, the plugin SHALL NOT invocar `sceSysconCtrlLED` durante a captura. (V060-03)

**Independent Test**: Stub de `sceSysconCtrlLED` e `sceKernelDelayThread` verificando a sequência exata de chamadas (`LED_OFF`/`LED_ON`) para sucesso, falha, falha de log e `LedFeedback = 0`.

---

### P1: Diagnóstico em runtime (`DebugLog`)

**User Story**: Como mantenedor ou usuário diagnosticando um problema no PSP, quero ativar logs em `prxshot.ini` sem precisar recompilar o plugin.

**Why P1**: Reduz drasticamente o ciclo de diagnóstico em hardware real quando ocorre problema de botão, `gameid` ou carregamento.

**Acceptance Criteria**

1. WHERE `DebugLog` for `0` ou ausente em `prxshot.ini`, the plugin SHALL NOT gravar mensagens informativas de `kprintf` no arquivo de log. (V060-04)
2. WHERE `DebugLog` for `1` em `prxshot.ini`, WHEN `kprintf` for chamado THEN o plugin SHALL gravar a mensagem truncada com segurança ao tamanho do buffer (sem overflow) usando fallback entre `ef0:/prxshot.log` e `ms0:/prxshot.log`. (V060-05)
3. The plugin SHALL continuar gravando falhas críticas de remoção (`Failed to remove incomplete BMP` / `PSCM.DAT`) via `klog_error` mesmo com `DebugLog = 0`. (V060-06)

**Independent Test**: Testes host com `minIni.c` real e stub de I/O cobrindo `DebugLog = 0`, `DebugLog = 1`, mensagem maior que o buffer e fallback `ms0:`/`ef0:`, além de erro crítico com `DebugLog = 0`.

---

### P1: Recuperação segura de thread inexistente

**User Story**: Como usuário de PSP, quero que o plugin volte a criar `PSCM.DAT` se o handle da thread anterior se tornar inválido, sem permitir duas threads simultâneas.

**Why P1**: Fecha o último débito real de confiabilidade apontado na verificação independente da `v0.5.0`.

**Acceptance Criteria**

1. IF `sceKernelReferThreadStatus` retornar `SCE_KERNEL_ERROR_UNKNOWN_THID` (`0x80020198`) THEN `check_pbp_thread` SHALL limpar `pbp_thread_id` para `-1`, definir `*pbp_created = 0` e retornar `0`. (V060-07)
2. IF `sceKernelReferThreadStatus` retornar qualquer outro erro negativo diferente de `SCE_KERNEL_ERROR_UNKNOWN_THID` THEN `check_pbp_thread` SHALL manter `pbp_thread_id` intacto e retornar `1`. (V060-08)

**Independent Test**: `tests/test_loop.c` exercitando retorno `0x80020198` (recupera e dispara nova thread), outro erro negativo (bloqueia nova thread até normalizar) e status `PSP_THREAD_STOPPED`.

---

### P2: Timestamp opcional em `ScreenshotName`

**User Story**: Como usuário que organiza ou apaga capturas com frequência, quero poder incluir data e hora no nome do arquivo para evitar renumeração após exclusões.

**Why P2**: Melhora a usabilidade sem ser pré-requisito para a confiabilidade básica.

**Acceptance Criteria**

1. WHEN `ScreenshotName` contiver `%s/` seguido de `%t` (e/ou `%04d`) e terminar em `.bmp` (ou `.png` onde habilitado), without especificadores não suportados, THEN `valid_picture_format` SHALL aceitar o formato e `update_filename` SHALL expandir `%t` para `AAAAMMDD_HHMMSS` usando `sceRtcGetCurrentClockLocalTime`. (V060-09)
2. IF `sceRtcGetCurrentClockLocalTime` falhar (`< 0`) ou o nome formatado exceder a capacidade do buffer THEN `update_filename` SHALL recair no padrão `%s/pic_%04d.bmp` sem gravar fora do buffer. (V060-10)

**Independent Test**: Testes host em `tests/test_filename.c` cobrindo `%s/shot_%t.bmp`, `%s/shot_%t_%04d.bmp`, `%t` duplicado/inválido, falha de RTC e limite de capacidade.

---

### P2: Cobertura de regressão `ERR-002`, warnings host e CI

**User Story**: Como mantenedor, quero que o fluxo completo `write_pbp` cubra `ERR-002`, que os testes host compilem sem warnings evitáveis e que o CI não emita aviso de Node.js 20.

**Why P2**: Garante manutenção limpa e evita regressões silenciosas.

**Acceptance Criteria**

1. WHEN `write_pbp` processar um PBP sintético com `TITLE` sem `\0` dentro de `value_size` (mas com `\0` em `value_size_with_padding`) THEN `tests/test_pbp_integration.c` SHALL verificar retorno `0` e `TITLE` NUL-terminado com `value_size + 1` no `PSCM.DAT` gerado. (V060-11)
2. WHEN a suíte host (`make -f tests/Makefile test`) for compilada em 64-bit THEN `tests/build/take_shot.inc` e `tests/build/pbp_thread.inc` SHALL compilar sem warnings `-Wpointer-to-int-cast` nem `-Wunused-parameter`. (V060-12)
3. WHEN o workflow `.github/workflows/build.yml` executar THEN ele SHALL usar versões das actions com suporte nativo a Node.js 24 (ou documentar indisponibilidade se a versão ainda não existir) e passar `test`, `sanitize`, `sync_docs.py --check` e `build`. (V060-13)

**Independent Test**: Executar `make -f tests/Makefile test`, `make -f tests/Makefile sanitize`, `make` em `pspdev/pspdev:latest` e verificar o run no GitHub Actions.

---

### P3: Formato PNG opcional (`ScreenshotFormat`)

**User Story**: Como usuário com pouco espaço no Memory Stick, quero poder salvar capturas em PNG sem perdas para economizar espaço mantendo BMP como padrão.

**Why P3**: Conveniência de armazenamento; envolve avaliar orçamento de RAM/stack e tamanho do `.prx` na fase de Design antes de implementar.

**Acceptance Criteria**

1. WHERE `ScreenshotFormat` for `BMP` ou ausente/inválido em `prxshot.ini`, the plugin SHALL gravar capturas em BMP 24-bit exatamente como na `v0.5.0`. (V060-14)
2. WHERE `ScreenshotFormat` for `PNG` em `prxshot.ini`, WHEN uma captura for executada THEN o plugin SHALL gravar um arquivo PNG válido (assinatura, `IHDR` 480×272 RGB 8-bit, `IDAT` com stream zlib válido e `IEND`) com limpeza transacional em erro e retorno `-2` se falhar ao remover arquivo parcial. (V060-15)

**Independent Test**: Validador Python independente (ex.: `zlib.decompress` + conferência de CRCs e 5 pixels de sonda nos 4 cantos e centro) + testes de falha de I/O e sanitizers.

---

## Edge Cases

- IF `sceSysconCtrlLED` retornar erro negativo THEN o plugin SHALL ignorar o erro sem interromper a captura nem alterar o resultado do BMP/PSCM.
- IF `DebugLog = 1` e ambos `ms0:` e `ef0:` estiverem indisponíveis THEN `kprintf` SHALL retornar sem travar o loop nem corromper `pending_log_errors` de falhas críticas.
- IF `ScreenshotName` usar `%t` duas vezes ou tiver `%t` com outro especificador inválido (ex.: `%x`) THEN `valid_picture_format` SHALL rejeitar e usar `%s/pic_%04d.bmp`.
- IF `ScreenshotName` tiver `%s/pic_%t.bmp` e já existir arquivo no mesmo segundo THEN `update_filename` SHALL rejeitar colisão ou incrementar sufixo sem sobrescrever o arquivo existente.
- IF `ScreenshotFormat = PNG` falhar por falta de memória de trabalho no kernel THEN `take_shot` SHALL liberar qualquer alocação obtida e retornar falha sem criar arquivo.
- WHEN `prxshot.ini` contiver exemplos de atalho para PSP Street (`0x000108` / `L + START` e `0x000201` / `R + SELECT`), the plugin SHALL continuar aceitando qualquer máscara hexadecimal válida.

---

## Implicit-Requirement Dimensions Sweep

| Dimension | Resolution |
| --- | --- |
| Input validation & bounds | V060-05 (`kprintf` limitado ao buffer), V060-09/10 (`%t`, limites), V060-14 (`ScreenshotFormat` inválido recai em `BMP`). |
| Failure / partial-failure states | V060-02 (LED de erro), V060-07/08 (recuperação de thread), V060-15 (PNG transacional), Edge Cases (erro de LED e falta de RAM). |
| Idempotency / retry / duplicate handling | Edge Case (colisão de `%t` no mesmo segundo sem sobrescrever arquivo existente). |
| Auth boundaries & rate limits | N/A because trata-se de plugin local single-user de PSP sem rede, contas ou controle de acesso. |
| Concurrency / ordering | V060-07/08 (`UNKNOWN_THID` vs outros erros para evitar duas `pbp_thread` simultâneas). |
| Data lifecycle / expiry | N/A because o plugin não expira nem remove capturas válidas do usuário. |
| Observability | V060-01/02 (LED), V060-04/05/06 (`DebugLog` e logs críticos). |
| External-dependency failure | V060-05 (fallback `ef0:`/`ms0:`), V060-10 (fallback de RTC), Edge Case (falha de `sceSysconCtrlLED`). |
| State-transition integrity | V060-01/02 (sempre restaurar `LED_ON`), V060-07/08 (transições de `pbp_thread_id` e `*pbp_created`). |

---

## Requirement Traceability

| Requirement ID | Story | Phase | Status |
| --- | --- | --- | --- |
| V060-01 | P1: Feedback visual por LED | Phase 1 (T2) | Verified |
| V060-02 | P1: Feedback visual por LED | Phase 1 (T2) | Verified |
| V060-03 | P1: Feedback visual por LED | Phase 1 (T2) | Verified |
| V060-04 | P1: Diagnóstico em runtime | Phase 1 (T1) | Verified |
| V060-05 | P1: Diagnóstico em runtime | Phase 1 (T1) | Verified |
| V060-06 | P1: Diagnóstico em runtime | Phase 1 (T1) | Verified |
| V060-07 | P1: Recuperação de thread | Phase 1 (T2) | Verified |
| V060-08 | P1: Recuperação de thread | Phase 1 (T2) | Verified |
| V060-09 | P2: Timestamp em ScreenshotName | Phase 2 (T3) | Verified |
| V060-10 | P2: Timestamp em ScreenshotName | Phase 2 (T3) | Verified |
| V060-11 | P2: Regressão ERR-002, warnings e CI | Phase 3 (T7) | Verified |
| V060-12 | P2: Regressão ERR-002, warnings e CI | Phase 3 (T7) | Verified |
| V060-13 | P2: Regressão ERR-002, warnings e CI | Phase 3 (T8) | Verified |
| V060-14 | P3: Formato PNG opcional | Phase 2 (T4/T6) | Verified |
| V060-15 | P3: Formato PNG opcional | Phase 2 (T5/T6) | Verified |

**Coverage:** 15 total, 0 mapped to tasks, 15 unmapped (fase Specify).

---

## Coverage (Join)

| Surface Route / Interface | Requirement IDs |
| --- | --- |
| `prxshot.ini` (`LedFeedback`, `DebugLog`, `ScreenshotName`, `ScreenshotFormat`) | V060-01, V060-03, V060-04, V060-05, V060-09, V060-10, V060-14, V060-15 |
| Atalho de captura e feedback `SCE_LED_POWER` | V060-01, V060-02, V060-03 |
| Logger (`kprintf`, `klog_error`) | V060-04, V060-05, V060-06 |
| Controle da `pbp_thread` (`check_pbp_thread`) | V060-07, V060-08 |
| Fluxo `write_pbp` / `sfo.c` (`ERR-002`) | V060-11 |
| Suíte host (`tests/Makefile`) e CI (`.github/workflows/build.yml`) | V060-12, V060-13 |

---

## Success Criteria

- Todos os critérios confirmados para a `v0.6.0` (P1 e, conforme aprovado, P2/P3) verificados por testes host, ASan/UBSan, build PSPSDK com zero símbolos indefinidos (`psp-nm -u prxshot.elf`) e validação independente (sensor de mutação).
- Feedback LED, `DebugLog` e `%t` (se incluídos) validados fisicamente no PSP Street antes de publicar a tag `v0.6.0`.
