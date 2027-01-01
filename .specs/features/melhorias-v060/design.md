# Melhorias v0.6.0 Design

**Spec**: `.specs/features/melhorias-v060/spec.md`
**Status**: Draft

---

## Architecture Overview

Todas as melhorias se encaixam nos módulos C existentes na raiz, adicionando apenas `png.c`/`png.h` para o encoder PNG opcional (P3) em streaming por linha (zero dependência externa e baixo uso de memória/stack em kernel mode).

```mermaid
graph TD
    INI["prxshot.ini"] --> MAIN["main.c (read_settings / capture_once / check_pbp_thread)"]
    MAIN --> LED["sceSysconCtrlLED (SCE_LED_POWER)"]
    MAIN --> LOG["logger.c / logger.h (debug_log + klog_error + kprintf)"]
    MAIN --> RTC["sceRtcGetCurrentClockLocalTime (%t)"]
    MAIN --> BMP["bitmap.c (BMP 24-bit)"]
    MAIN --> PNG["png.c (PNG RGB 8-bit em streaming)"]
    MAIN --> PBP["pbp.c / sfo.c (PSCM.DAT)"]
```

---

## Code Reuse Analysis

### Existing Components to Leverage

| Component | Location | How to Use |
| --- | --- | --- |
| `klog_error` / `kwrite` | `logger.c` | Reusar fallback `ef0:`/`ms0:` e escrita curta no `kprintf` em runtime. |
| `valid_picture_format` / `update_filename` | `main.c` | Estender para `%t`, extensão `.bmp`/`.png` e colisão no mesmo segundo. |
| `check_pbp_thread` | `main.c` | Adicionar comparação explícita com `SCE_KERNEL_ERROR_UNKNOWN_THID` (`0x80020198`). |
| Conversão de pixel 565/5551/4444/8888 | `bitmap.c` | Extrair helper `read_pixel_rgb` ou reutilizar lógica de conversão por linha para BMP e PNG sem duplicação. |
| Escrita exclusiva + remoção parcial | `bitmap.c` | Reaplicar exatamente o mesmo contrato (`-1` falha geral, `-2` falha ao remover arquivo parcial) em `png.c`. |
| `minIni.c` | `minIni.c` | Ler `LedFeedback`, `DebugLog` e `ScreenshotFormat` sem alterar o parser. |

### Integration Points

| System | Integration Method |
| --- | --- |
| `libpspkernel.a` | `sceSysconCtrlLED` (já disponível no link padrão). |
| `libpsprtc_driver.a` | Adicionar `-lpsprtc_driver` em `LIBS` no `Makefile` para `sceRtcGetCurrentClockLocalTime`. |
| `pspkerror.h` | Macro `SCE_KERNEL_ERROR_UNKNOWN_THID` (`0x80020198`). |
| `tests/Makefile` | Adicionar `test_png` + `verify_png.py` e corrigir extração/casts host 64-bit. |
| `.github/workflows/build.yml` | Atualizar versões das actions se houver major com Node.js 24 nativo. |

---

## Components

### 1. Logger em runtime (`logger.h`, `logger.c`)
- **Purpose**: Controlar emissão de `kprintf` em runtime via `DebugLog` (padrão `0`) com `snprintf` limitado a `256` bytes e fallback `ef0:`/`ms0:`.
- **Location**: `logger.h`, `logger.c`
- **Interfaces**:
  - `extern int debug_log_enabled;` (iniciado em `0`)
  - `void klog_debug(const char *basedir, const char *format, ...);` (no-op imediato quando `!debug_log_enabled`; usa `vsnprintf` em buffer local de `256` bytes e chama `klog_error`, ignorando falha sem alterar `pending_log_errors`)
  - `#define kprintf(...) klog_debug(screenshot_basedir, __VA_ARGS__)` (ou `klog_debug_msg` onde `screenshot_basedir` não é visível, usando `"ms0:"` como fallback padrão)
- **Dependencies**: `<stdarg.h>`, `<stdio.h>`, `klog_error`
- **Reuses**: `klog_error` em `logger.c`.

### 2. Feedback LED e recuperação de thread (`main.c`)
- **Purpose**: Pulsar `SCE_LED_POWER` (1 pulso OK, 3 pulsos erro/log) respeitando `LedFeedback`, e recuperar `pbp_thread_id` quando `sceKernelReferThreadStatus` retornar `SCE_KERNEL_ERROR_UNKNOWN_THID`.
- **Location**: `main.c`
- **Interfaces**:
  - `static void pulse_led(int count);` — se `!led_feedback`, retorna sem chamar `sceSysconCtrlLED`; caso contrário alterna `LED_OFF`/`LED_ON` com `sceKernelDelayThread(100000)` e sempre finaliza com `LED_ON`, ignorando erros negativos de `sceSysconCtrlLED`.
  - `check_pbp_thread(int *pbp_created)` — quando `ref == (int)SCE_KERNEL_ERROR_UNKNOWN_THID`, zera `pbp_thread_id = -1`, `*pbp_created = 0` e retorna `0`; para qualquer outro `ref < 0`, mantém `pbp_thread_id` e retorna `1`.
- **Dependencies**: `pspsyscon.h`, `pspkerror.h`
- **Reuses**: `capture_once`, `check_pbp_thread`, `read_settings`.

### 3. Timestamp `%t` e extensão `.bmp`/`.png` (`main.c`)
- **Purpose**: Suportar `%t` (`AAAAMMDD_HHMMSS`) em `ScreenshotName` e extensão `.png` quando `ScreenshotFormat = PNG`, evitando colisão no mesmo segundo e qualquer overflow.
- **Location**: `main.c`
- **Interfaces**:
  - `valid_picture_format(const char *format)` — aceita prefixo `%s/`, no máximo um `%04d`, no máximo um `%t`, ao menos um deles, sem `/` ou `\` ou bytes `< 32`, e sufixo `.bmp` ou `.png`.
  - `update_filename(const char *basedir, char *filename)` — expande `%t` via `sceRtcGetCurrentClockLocalTime`; se o RTC falhar (`< 0`), o buffer estourar ou a colisão de `%t` (sem `%04d`) ocorrer no mesmo segundo, recai em `%s/pic_%04d.bmp` (ou `.png` quando `format_png`).
- **Dependencies**: `psprtc.h` (`-lpsprtc_driver`)
- **Reuses**: `validate_picture_setting`, `update_filename`.

### 4. Encoder PNG em streaming (`png.c`, `png.h`, `bitmap.c`)
- **Purpose**: Gravar PNG RGB 8-bit `480×272` válido sem bibliotecas externas e com buffer de trabalho mínimo, mantendo escrita exclusiva e limpeza transacional (`-1`/`-2`).
- **Location**: `png.c`, `png.h` (e helper `convert_row_rgb` compartilhado de `bitmap.c`)
- **Interfaces**:
  - `int bitmapWriteRowRgb(const void *frame_addr, int format, int stride, int y, unsigned char *rgb_out);` (em `bitmap.c`/`bitmap.h`) — converte uma linha `y` (top-down) de 480 pixels para RGB 8-bit usando a largura real `stride`.
  - `int pngWrite(const void *frame_addr, int format, int stride, const char *path);` (em `png.c`/`png.h`) — grava assinatura PNG, `IHDR` (480×272, bit depth 8, color type 2 RGB), `IDAT` com stored DEFLATE (blocos ≤ 65535 B, header zlib `0x78 0x01`, Adler-32 final) e `IEND`, usando CRC-32 IEEE em todos os chunks. Fecha sempre o `fd`; em erro tenta `sceIoRemove` e retorna `-2` se a remoção falhar.
- **Dependencies**: `pspiofilemgr.h`, `bitmap.h`
- **Reuses**: Lógica de conversão de pixels de `bitmap.c`.

---

## Error Handling Strategy

| Error Scenario | Handling | User Impact |
| --- | --- | --- |
| `sceSysconCtrlLED` falha (`< 0`) | Ignora retorno negativo, tenta restaurar `LED_ON`, não altera resultado da captura | Captura continua normalmente |
| `DebugLog = 1` com `ms0:` e `ef0:` indisponíveis | `klog_debug` ignora retorno `< 0` e não toca em `pending_log_errors` | Sem travamento nem falso alarme de falha crítica |
| `sceKernelReferThreadStatus` retorna `UNKNOWN_THID` | Limpa `pbp_thread_id = -1`, `*pbp_created = 0`, retorna `0` | Próxima captura retenta criação de `PSCM.DAT` |
| `sceKernelReferThreadStatus` retorna outro erro `< 0` | Mantém `pbp_thread_id`, retorna `1` | Previne concorrência sobre `PSCM.DAT` |
| `sceRtcGetCurrentClockLocalTime` falha ou colisão `%t` | Fallback para `%s/pic_%04d.<ext>` | Nenhum arquivo sobrescrito nem overflow |
| Falha de escrita/close no PNG | Fecha `fd`, tenta `sceIoRemove`, retorna `-1` (ou `-2` se remoção falhar) | Mesmo contrato transacional do BMP |

---

## Risks & Concerns

| Concern | Location (file:line) | Impact | Mitigation |
| --- | --- | --- | --- |
| `sceSysconCtrlLED` pode não funcionar da mesma forma em todos os modelos ou CFWs (ex.: `PSP Street`) | `main.c` | Sem pulso de LED visível | Erro é ignorado silenciosamente; validar fisicamente no PSP Street antes da `v0.6.0`. |
| PNG sem compressão DEFLATE real (stored blocks) gera ~392 KB (mesmo tamanho do BMP) | `png.c` | Não economiza espaço no MS, apenas entrega formato PNG válido e rápido | Documentar claramente no `README.md`/`prxshot.ini`; manter como base limpa para futura compressão DEFLATE se necessário. |
| Buffer de `klog_debug` (`256 B`) na stack em `thread_start` / `write_pbp` | `logger.c` | Aumento de uso de stack (limite 4096 B) | Usar `static char buffer_log[256]` protegido apenas para logging sequencial ou verificar stack com `psp-objdump -d` após o build (pior caminho hoje ~720 B, sobra > 3 KB). |
| Link de `-lpsprtc_driver` em modo kernel | `Makefile` | Possível import inválido se não suportado | Validar imediatamente no Docker `pspdev/pspdev:latest` com `make && test -z "$(psp-nm -u prxshot.elf)"`. |
| Avisos host 64-bit em `take_shot.inc` e `pbp_thread.inc` | `tests/extract_capture.py` | Ruído nos logs de teste | Ajustar `extract_capture.py` / `tests/test_capture.c` sem alterar o comportamento no PSP. |

---

## Tech Decisions

| Decision | Choice | Rationale |
| --- | --- | --- |
| Formato de `IDAT` em `png.c` | Stored DEFLATE em streaming (blocos ≤ 65535 B) + CRC-32 + Adler-32 | Zero alocação extra de heap, zero lib externa, código pequeno e 100% compatível com qualquer decoder PNG; evita risco de OOM em kernel mode. |
| `DebugLog` com `vsnprintf` | `klog_debug(basedir, fmt, ...)` em `logger.c` | Unifica o caminho de log (elimina divergência entre `kprintf` em `logger.h` e `klog_error` em `logger.c`) e impede buffer overflow que `sprintf` permitia. |
| `sceSysconCtrlLED` | Usar `SCE_LED_POWER` (`1`) e sempre terminar em `LED_ON` | Única constante oficial em `pspsyscon.h`; garante que o LED nunca fique apagado em saída normal ou erro. |
| `actions/*` no CI | Atualizar para majors com Node.js 24 quando publicados (ou registrar pendência caso `v5` ainda não esteja disponível no marketplace) | Não inventar versão inexistente; checar via `gh` ou `search_web` durante a tarefa. |
