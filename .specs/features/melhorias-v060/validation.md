# Validação: melhorias e funcionalidades v0.6.0 (`melhorias-v060`)

**Result**: PASS  
**Data:** 2027-01-01  
**Diff range:** `a58f82d..4e3477f`  
**Spec:** `.specs/features/melhorias-v060/spec.md`

## Resumo executivo

Re-verificação independente #2 (`author != verifier`, em cópia isolada removida ao final) aprovou com **10/10 mutações detectadas (`M1`–`M10`)**, **zero warnings** em `-std=c99 -Wall -Wextra` no host, **12/12 executáveis + `verify_bmp.py` + `verify_png.py`** aprovados tanto no host Windows quanto em Linux com **AddressSanitizer e UndefinedBehaviorSanitizer**, e build limpo PSPSDK (`pspdev/pspdev:latest`) com **zero warnings** e **zero símbolos indefinidos**.

## Evidências por requisito (`V060-01` a `V060-15`)

| Req | Evidência (`arquivo:linha`) | Resultado |
| --- | --- | --- |
| V060-01 | `main.c:466-475`, `main.c:542`, `tests/test_loop.c:89-90` (`led_off_count == 1 && led_on_count == 1 && led_last == LED_ON`) | PASS |
| V060-02 | `main.c:508,524,533,538`, `tests/test_loop.c:92,94,100` (`led_off_count == 3 && led_on_count == 3 && led_last == LED_ON`); M4 morta | PASS |
| V060-03 | `main.c:468`, `tests/test_loop.c:95-96` (`led_feedback = 0; led_calls == 0`); M3 morta | PASS |
| V060-04 | `logger.c:23,48-50`, `logger.h:33-37`, `main.c:393`, `tests/test_logger.c:41-43`; M1 morta | PASS |
| V060-05 | `logger.h:27,35-37`, `logger.c:40-46,51-58`, `tests/test_logger.c:47-58`; M2 morta | PASS |
| V060-06 | `logger.c:41-47`, `tests/test_logger.c:41,44-45` | PASS |
| V060-07 | `main.c:497-501`, `tests/test_loop.c:102-103` (`refer_error = 2; pbp_thread_id == -1 && created == 0`); M5 morta | PASS |
| V060-08 | `main.c:502-503`, `tests/test_loop.c:104-105` (`refer_error = 1; pbp_thread_id == 7 && created == 1`) | PASS |
| V060-09 | `main.c:128-151,158-165,167-190`, `Makefile:3`, `tests/test_filename.c:42-49`; M6 morta | PASS |
| V060-10 | `main.c:199-221`, `tests/test_filename.c:50-56` (`rtc_fail = 1`, `file_collision = 1`, limite buffer) | PASS |
| V060-11 | `tests/test_pbp_integration.c:153-176` (`ERR-002` ponta a ponta via `write_pbp`, `out_title.value_size == 13`) | PASS |
| V060-12 | `tests/extract_capture.py:7,11`, `mingw32-make -f tests/Makefile test` (`WARNINGS_TOTAL=0`) | PASS |
| V060-13 | `.github/workflows/build.yml:10,21,26` (`actions/checkout@v7`, `actions/upload-artifact@v7`, `0` tabs); `sync_docs.py --check` OK | PASS (run remoto pendente de push) |
| V060-14 | `main.c:71,102-120,396-402`, `bitmap.c:61-135`, `tests/test_bitmap.c` (22 cenários), `tests/verify_bmp.py` | PASS |
| V060-15 | `png.c:11-14,68-140`, `main.c:102-107,479-480,531-532`, `tests/test_png.c` (13 cenários), `tests/verify_png.py`; M7, M8, M9, M10 mortas | PASS |

## Sensor de mutação (`10/10` detectadas)

| ID | Arquivo | Mutação | Resultado | Teste que matou |
| --- | --- | --- | --- | --- |
| M1 | `logger.c:50` | Ignorar `!debug_log_enabled` em `klog_debug_write` | KILLED | `test_logger` |
| M2 | `logger.c:51` | Remover truncamento em `klog_debug_write` | KILLED | `test_logger` |
| M3 | `main.c:468` | Remover guarda `!led_feedback` em `pulse_led` | KILLED | `test_loop` |
| M4 | `main.c:540` | Trocar `pulse_led(3)` por `pulse_led(1)` na falha | KILLED | `test_loop` |
| M5 | `main.c:498` | Remover ramo `SCE_KERNEL_ERROR_UNKNOWN_THID` | KILLED | `test_loop` |
| M6 | `main.c:139` | Aceitar `%t` duplicado em `valid_picture_format` | KILLED | `test_filename` |
| M7 | `png.c:140` | Retornar `-1` em vez de `-2` na falha de remoção PNG | KILLED | `test_png` |
| M8 | `png.c:132` | Corromper CRC do `IDAT` | KILLED | `verify_png.py` |
| M9 | `main.c:102` | Ignorar `if (screenshot_format_png)` em `take_shot` | KILLED | `test_capture` |
| M10 | `main.c:480,532` | Trocar mensagem PNG por BMP em erro de remoção | KILLED | `test_loop` |

*Nota não bloqueante:* o sub-caso isolado de mutar apenas `retry_failed_logs` (`main.c:480`) sobreviveu; a recomendação fica registrada para futura ampliação de `tests/test_loop.c`.

## Gates executados

- `mingw32-make -f tests/Makefile test`: **12/12 + `verify_bmp.py` + `verify_png.py`**, **0 warnings**.
- `make -f tests/Makefile PYTHON=python3 sanitize` (Linux Docker ASan/UBSan): **12/12 + validadores Python**.
- `make clean && make` (`pspdev/pspdev:latest`): **zero warnings**, **zero símbolos indefinidos** (`psp-nm -u prxshot.elf`).
- `RESTORED_BASELINE rc=0`, repositório principal intacto e cópia temporária removida.
- Pendente após autorização de push: run remoto do CI, teste físico das novas opções (`LedFeedback`, `DebugLog`, `%t`, `PNG`) no PSP Street e eventual tag/release `v0.6.0`.


## Validação física no PSP Street (2027-01-01)

- **Build instalado:** `prxshot.prx` (`31678 B`, commit `40bdd43`, SHA-256 `aedfffe258dab2ef...`), `LedFeedback = 1`, `DebugLog = 1`, `ScreenshotFormat = PNG`, `ScreenshotName = %s/shot_%t.png`, `ScreenshotKey = 0x000101`.
- **CI remoto:** GitHub Actions run `53178377797` (`actions/*@v7`, Node.js 24 sem warnings de depreciação) — **PASS** (`test` 8s + `build` 18s).
- **Hardware (`D:\PSP\SCREENSHOT\` + `D:\prxshot.log`):**
  - `ScreenshotFormat = PNG` e `%t` (**V060-09, V060-15**): **PASS** — 6 PNGs `480×272` RGB8 (`392045 B`) validados (assinatura, `IHDR`, CRCs, `zlib.decompress`, `IEND` e amostragem de pixels): 4 em `XMB/`, 1 em `PS9450B3D2/` e 1 em `PSA8F0650C/`.
  - `DebugLog = 1` (**V060-05**): **PASS** — `D:\prxshot.log` gravado corretamente com todos os eventos de inicialização, captura e `PSCM.DAT`.
  - `LedFeedback = 1` (**V060-01**): **sem indicação visual no LED Power no PSP Street (`model=8`)** — aberto como débito técnico **`DEB-TEC-001`** (`docs/debitos-tecnicos/DEB-TEC-001-led-power-sem-indicacao-psp-street.md`).
  - Achado extra no log: `Failed to create ms0:/PSP/SCREENSHOT/XMB/PSCM.DAT: 80010011` (`EEXIST`) — aberto como débito técnico **`DEB-TEC-002`** (`docs/debitos-tecnicos/DEB-TEC-002-pscm-retentativa-eexist.md`).
