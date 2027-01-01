# Tarefas: melhorias e funcionalidades v0.6.0 do ShadowShot

## Execution Protocol (MANDATORY -- do not skip)

Implement these tasks with the `spec-driven` skill: **activate it by name and follow its Execute flow and Critical Rules.**

---

**Design**: `.specs/features/melhorias-v060/design.md`
**Status**: Draft

---

## Test Coverage Matrix

> Generated from codebase, `AGENTS.md`, `.github/workflows/build.yml`, and `spec.md`.

| Code Layer | Required Test Type | Coverage Expectation | Location Pattern | Run Command |
| --- | --- | --- | --- | --- |
| Logger (`logger.c`, `logger.h`) | unit + integration | 1:1 com V060-04, V060-05, V060-06 + fallback + truncamento + ambos logs falhando | `tests/test_logger.c` | `make -f tests/Makefile test` |
| Captura/loop/config/LED/thread (`main.c`) | unit + integration | 1:1 com V060-01 a V060-03, V060-07 a V060-10 + edge cases de LED e RTC | `tests/test_loop.c`, `tests/test_filename.c`, `tests/test_capture.c` | `make -f tests/Makefile test` |
| Bitmap/PNG (`bitmap.c`, `png.c`) | unit + validador Python | 1:1 com V060-14, V060-15 + 4 formatos × strides 480/512 + falhas de escrita/close/remove | `tests/test_bitmap.c`, `tests/test_png.c`, `tests/verify_png.py` | `make -f tests/Makefile test` |
| Integração PBP/SFO (`pbp.c`, `sfo.c`) | integration | V060-11 (`ERR-002` ponta a ponta via `write_pbp`) | `tests/test_pbp_integration.c` | `make -f tests/Makefile test` |
| Infra/CI/build (`tests/extract_capture.py`, `.github/workflows/build.yml`, `Makefile`) | build gate | Zero warnings host alvo (V060-12), CI verde (V060-13), build PSP limpo sem símbolos indefinidos | `tests/Makefile`, `.github/workflows/build.yml` | `make` / `sanitize` |

## Gate Check Commands

| Gate Level | When to Use | Command |
| --- | --- | --- |
| Quick | Após tarefas com testes host | `mingw32-make -f tests/Makefile test` |
| Full | Após tarefas com sanitizers / integração completa | `make -f tests/Makefile PYTHON=python3 sanitize` (Linux/Docker) |
| Build | Ao concluir fase ou alterar `Makefile` / `imports` / CI | `docker run --rm -v "$PWD:/work" -w /work pspdev/pspdev:latest sh -c 'make clean && make && test -z "$(psp-nm -u prxshot.elf)"'` |

---

## Execution Plan

```text
Phase 1: Logger e confiabilidade (P1)
T1 -> T2

Phase 2: Timestamp e PNG (P2/P3)
T3 -> T4 -> T5 -> T6

Phase 3: Regressão, higiene e CI (P2)
T7 -> T8
```

---

## Task Breakdown

### Phase 1: Logger e confiabilidade (P1)

### T1: Implementar `DebugLog` em runtime em `logger.c`
**Status**: Concluída (gate Quick aprovado: 11/11 + `verify_bmp.py`).
**What**: Adicionar `debug_log_enabled` e `klog_debug` (com `vsnprintf` em buffer limitado de 256 bytes e fallback `ef0:`/`ms0:`), mantendo `klog_error` ativo mesmo com `DebugLog = 0`, com testes em `tests/test_logger.c`.
**Where**: `logger.c`
**Depends on**: None
**Reuses**: `klog_error` em `logger.c`
**Requirement**: V060-04, V060-05, V060-06
**Done when**:
- [ ] `klog_debug` é no-op quando `debug_log_enabled == 0`
- [ ] `klog_debug` trunca com segurança mensagens > 255 bytes e faz fallback `ms0:`/`ef0:`
- [ ] `klog_error` continua gravando mesmo com `debug_log_enabled == 0`
- [ ] Gate Quick passa (`test_logger` atualizado com cenários de `DebugLog`)
**Tests**: unit
**Gate**: Quick

### T2: Adicionar feedback LED, `DebugLog` e recuperação `UNKNOWN_THID` em `main.c`
**Status**: Concluída (gate Quick + Build PSP limpo sem símbolos indefinidos; `capture loop: 27 scenarios passed`).
**What**: Ler `LedFeedback` e `DebugLog` de `prxshot.ini`, implementar `pulse_led` (1 pulso OK, 3 erro/log, restaura `LED_ON`, ignora erro negativo) e recuperar `pbp_thread_id` quando `sceKernelReferThreadStatus` retornar `SCE_KERNEL_ERROR_UNKNOWN_THID` (`0x80020198`), com testes em `tests/test_loop.c`.
**Where**: `main.c`
**Depends on**: T1
**Reuses**: `check_pbp_thread`, `capture_once`, `read_settings`
**Requirement**: V060-01, V060-02, V060-03, V060-07, V060-08
**Done when**:
- [ ] `LedFeedback = 0` não invoca `sceSysconCtrlLED`
- [ ] Sucesso pulsa 1 vez; falha de captura ou falha de log pulsa 3 vezes; termina em `LED_ON`
- [ ] `SCE_KERNEL_ERROR_UNKNOWN_THID` limpa `pbp_thread_id`, zera `*pbp_created` e permite nova thread
- [ ] Outro erro negativo mantém `pbp_thread_id` e bloqueia nova thread
- [ ] Gate Quick passa (`test_loop` cobre todos os cenários)
**Tests**: integration
**Gate**: Quick

---

### Phase 2: Timestamp e PNG (P2/P3)

### T3: Suportar placeholder `%t` em `ScreenshotName` e linkar `-lpsprtc_driver`
**Status**: Concluída (gate Build aprovado: `filename: 14 scenarios passed` + `prxshot.prx` sem símbolos indefinidos com `-lpsprtc_driver`).
**What**: Atualizar `valid_picture_format` e `update_filename` em `main.c` para `%t` (`AAAAMMDD_HHMMSS` via `sceRtcGetCurrentClockLocalTime`), rejeitar `%t` duplicado/inválido e recair no padrão em erro de RTC, overflow ou colisão no mesmo segundo, com testes em `tests/test_filename.c` e atualização de `-lpsprtc_driver` no `Makefile`.
**Where**: `main.c`
**Depends on**: T2
**Reuses**: `valid_picture_format`, `update_filename`
**Requirement**: V060-09, V060-10
**Done when**:
- [ ] `%s/shot_%t.bmp` e `%s/shot_%t_%04d.bmp` são aceitos e expandidos corretamente
- [ ] `%t` duplicado ou combinado com especificador inválido recai em `%s/pic_%04d.bmp`
- [ ] Falha de `sceRtcGetCurrentClockLocalTime`, overflow ou colisão no mesmo segundo recai em `%s/pic_%04d.bmp`
- [ ] Build PSP linka `-lpsprtc_driver` sem símbolos indefinidos
**Tests**: unit
**Gate**: Build

### T4: Extrair helper de conversão por linha em `bitmap.c`
**Status**: Concluída (gate Quick aprovado: `bitmap: 22 scenarios passed` + `verify_bmp.py`).
**What**: Extrair `bitmapWriteRowRgb` de `bitmap.c` (sem mudar saída BMP) para reaproveitar os 4 formatos (565, 5551, 4444, 8888) e largura real `stride` no encoder PNG.
**Where**: `bitmap.c`
**Depends on**: T3
**Reuses**: Conversores existentes em `bitmap.c`
**Requirement**: V060-14
**Done when**:
- [ ] `bitmapWrite` mantém saída byte-a-byte idêntica (`test_bitmap` 18 cenários + `verify_bmp.py` passam)
- [ ] `bitmapWriteRowRgb` converte corretamente os 4 formatos com stride 480 e 512 e rejeita stride < 480 ou formato inválido
**Tests**: unit
**Gate**: Quick

### T5: Implementar encoder PNG em streaming em `png.c`
**Status**: Concluída (gate Full aprovado: `PNG: 9 scenarios passed`, `verify_png.py`, ASan/UBSan 12/12 + `png.o` PSPSDK zero warnings).
**What**: Criar `png.c` (e `png.h`) com CRC-32 IEEE, Adler-32, stored DEFLATE em streaming (blocos ≤ 65535 B), escrita exclusiva e limpeza transacional (`-1`/`-2`), mais `tests/test_png.c` e `tests/verify_png.py`.
**Where**: `png.c`
**Depends on**: T4
**Reuses**: `bitmapWriteRowRgb` e padrão transacional de `bitmap.c`
**Requirement**: V060-15
**Done when**:
- [ ] `verify_png.py` valida assinatura PNG, `IHDR` 480×272 RGB 8-bit, CRCs de todos os chunks, `zlib.decompress` do `IDAT`, `IEND` e 5 pixels de sonda
- [ ] Falhas injetadas de escrita, fechamento e remoção retornam `-1`/`-2` e não sobrescrevem arquivo preexistente
- [ ] Build PSP e sanitizers ASan/UBSan passam
**Tests**: unit
**Gate**: Full

### T6: Integrar `ScreenshotFormat` (`BMP`/`PNG`) no fluxo de captura
**Status**: Concluída (gate Build aprovado: `capture: 13`, `filename: 16` + `prxshot.prx` com `png.o` sem símbolos indefinidos).
**What**: Ler `ScreenshotFormat` de `prxshot.ini` em `main.c`, usar `BMP` para valor ausente/inválido e `PNG` (`pngWrite`) quando configurado, mantendo `.png` em `valid_picture_format` e atualização do `Makefile` (`png.o`), com testes em `tests/test_capture.c` e `tests/test_filename.c`.
**Where**: `main.c`
**Depends on**: T5
**Reuses**: `read_settings`, `take_shot`, `pngWrite`, `bitmapWrite`
**Requirement**: V060-14, V060-15
**Done when**:
- [ ] `ScreenshotFormat` ausente ou inválido usa `BMP`
- [ ] `ScreenshotFormat = PNG` chama `pngWrite`, propaga `-1`/`-2` e libera memória em todos os caminhos
- [ ] Gate Full e Build PSP passam
**Tests**: integration
**Gate**: Build

---

### Phase 3: Regressão, higiene e CI (P2)

### T7: Cobrir regressão `ERR-002` em `write_pbp` e limpar warnings host 64-bit
**Status**: Concluída (gate Full aprovado: 12/12 + `verify_bmp.py` + `verify_png.py` com **zero warnings** em `-Wall -Wextra` e ASan/UBSan).
**What**: Adicionar em `tests/test_pbp_integration.c` o fluxo `write_pbp` completo a partir de PBP sintético com `TITLE` sem `\0` em `value_size` (confirmando `value_size + 1` NUL-terminado no `PSCM.DAT`) e limpar `-Wpointer-to-int-cast` / `-Wunused-parameter` nos snippets gerados por `tests/extract_capture.py`.
**Where**: `tests/test_pbp_integration.c`
**Depends on**: T6
**Reuses**: Fixtures existentes em `tests/test_pbp_integration.c`
**Requirement**: V060-11, V060-12
**Done when**:
- [ ] `test_pbp_integration` verifica `ERR-002` ponta a ponta via `write_pbp`
- [ ] `make -f tests/Makefile test` compila sem warnings `-Wpointer-to-int-cast` e `-Wunused-parameter`
- [ ] Gate Full passa (ASan + UBSan)
**Tests**: integration
**Gate**: Full

### T8: Atualizar CI (Node.js 24) e validar entrega completa
**Status**: Concluída (actions atualizadas para `v7`; `prxshot.elf` `text=21253 / data=12 / bss=716`, pior caminho de stack ~1712 B < 4096 B, zero símbolos indefinidos).
**What**: Verificar e atualizar versões de `actions/checkout` e `actions/upload-artifact` em `.github/workflows/build.yml` (ou documentar se ainda não houver release Node 24 nativa) e garantir execução de `test_png`, `verify_png.py`, `test`, `sanitize`, `sync_docs.py --check` e `build`.
**Where**: `.github/workflows/build.yml`
**Depends on**: T7
**Reuses**: Workflow existente em `.github/workflows/build.yml`
**Requirement**: V060-13
**Done when**:
- [ ] Workflow atualizado e válido (0 tabs, todos os testes novos incluídos)
- [ ] Gate Build PSP e verificação de stack frames (`psp-objdump -d prxshot.elf`) concluídos sem símbolos indefinidos
**Tests**: none
**Gate**: Build

---

## Diagram-Definition Cross-Check

| Task | Depends On (task body) | Diagram Shows | Status |
| --- | --- | --- | --- |
| T1 | None | início | ✅ Match |
| T2 | T1 | T1 → T2 | ✅ Match |
| T3 | T2 | T2 → T3 | ✅ Match |
| T4 | T3 | T3 → T4 | ✅ Match |
| T5 | T4 | T4 → T5 | ✅ Match |
| T6 | T5 | T5 → T6 | ✅ Match |
| T7 | T6 | T6 → T7 | ✅ Match |
| T8 | T7 | T7 → T8 | ✅ Match |

## Test Co-location Validation

| Task | Code Layer Created/Modified | Matrix Requires | Task Says | Status |
| --- | --- | --- | --- | --- |
| T1 | Logger (`logger.c`) | unit | unit | ✅ OK |
| T2 | Captura/loop/config (`main.c`) | integration | integration | ✅ OK |
| T3 | Captura/loop/config (`main.c`) | unit | unit | ✅ OK |
| T4 | Bitmap/PNG (`bitmap.c`) | unit | unit | ✅ OK |
| T5 | Bitmap/PNG (`png.c`) | unit | unit | ✅ OK |
| T6 | Captura/loop/config (`main.c`) | integration | integration | ✅ OK |
| T7 | Integração PBP/SFO (`tests/test_pbp_integration.c`) | integration | integration | ✅ OK |
| T8 | Infra/CI (`.github/workflows/build.yml`) | build gate | none | ✅ OK |
