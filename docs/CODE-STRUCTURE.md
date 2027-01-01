# 🗺️ Estrutura de Código e Arquitetura — prxshot

> Este mapa orienta humanos e agentes de IA sobre a responsabilidade de cada arquivo e as fronteiras do projeto. Mantenha este arquivo sincronizado sempre que criar ou mover módulos.

---

## 🏗️ Visão Geral da Arquitetura

- **Modelo:** Plugin PRX em modo kernel para PSP (`-nostdlib`, `USE_KERNEL_LIBC = 1`, `USE_KERNEL_LIBS = 1`).
- **Linguagem & Toolchain:** C99 e assembly MIPS, compilados com PSPSDK (`psp-gcc`, `psp-fixup-imports`, `psp-prxgen`).
- **Ponto de Entrada:** `module_start` / `thread_start` em [main.c](../main.c).
- **Bibliotecas ligadas:** `-lpsprtc_driver` (timestamp `%t` via `sceRtcGetCurrentClockLocalTime`) além das bibliotecas padrão de kernel (`sceSysconCtrlLED` em `libpspkernel.a`).
- **Artefato Final:** `prxshot.prx` (gerado a partir de `prxshot.elf` via [Makefile](../Makefile)).

---

## 📂 Mapa de Diretórios e Arquivos

```text
ShadowShot/
├── main.c                  # Ciclo de vida do plugin, hooks, config, nomes (%t/%04d), LED, captura e thread PSCM
├── bitmap.c / bitmap.h     # Conversão de framebuffer (bitmapWriteRowRgb) e escrita transacional BMP 24-bit
├── png.c / png.h           # Encoder PNG RGB 8-bit em streaming (stored DEFLATE, CRC-32, Adler-32) sem heap extra
├── pbp.c / pbp.h           # Leitura/validação de PBP, gameid (SHA-1/DISC_ID) e escrita transacional de PSCM.DAT
├── sfo.c / sfo.h           # Validação/leitura de PARAM.SFO e xmb.sfo (incluindo ERR-002 e bytes pós-SFO)
├── logger.c / logger.h     # kwrite, klog_error (fallback ms0:/ef0:), klog_debug_write e macro kprintf (DebugLog)
├── kalloc.c / kalloc.h     # Alocação e liberação de blocos de memória do kernel PSP
├── minIni.c / minIni.h     # Parser INI somente leitura para prxshot.ini
├── minGlue.h               # Adaptação do minIni para APIs de arquivo do PSPSDK
├── imports.S / exports.exp # Imports de stubs do sistema e tabela de exports do módulo PRX
├── pspdefs.h               # Definições complementares de estruturas do PSP
├── prxshot.ini             # Configuração padrão do plugin
├── xmb.sfo                 # Metadados base usados ao criar PSCM.DAT no VSH
├── default_icon0.png       # Ícone padrão quando não há ícone de origem
├── tests/                  # Suíte de testes host em C99 (12 executáveis), ASan/UBSan e validadores Python
│   ├── include/            # Headers stub do PSPSDK para compilação host
│   ├── Makefile            # Alvos test, sanitize e clean
│   ├── verify_bmp.py       # Validador independente de BMP 480x272x24
│   ├── verify_png.py       # Validador independente de PNG (IHDR, CRCs, zlib IDAT, IEND)
│   └── *.c / *.py          # Testes unitários e de integração
├── scripts/                # Utilitários de governança (sync_docs.py)
├── .github/workflows/      # CI (actions/*@v7): host, ASan/UBSan, sync_docs.py --check e build PSP
└── docs/                   # Governança, postmortems, débitos técnicos, aprendizados e roteiro PSP
```

### Responsabilidades dos Módulos Principais

| Arquivo | Responsabilidade | Limites / Invariantes |
| :--- | :--- | :--- |
| `main.c` | Inicialização, leitura de `prxshot.ini` (`DebugLog`, `LedFeedback`, `ScreenshotFormat`, `ScreenshotName`), `take_shot`, timestamp `%t`, `pulse_led`, controle da `pbp_thread` (`UNKNOWN_THID`) e retentativa de logs | Não criar segunda `pbp_thread` enquanto o status não confirmar encerramento ou `UNKNOWN_THID`; liberar memória em todos os caminhos |
| `bitmap.c` | Rejeitar formato/stride inválidos, expor `bitmapWriteRowRgb` (4 formatos) e gravar BMP de forma exclusiva | Nunca sobrescrever arquivo preexistente; retornar `-2` se falhar ao remover BMP parcial |
| `png.c` | Gravar PNG 480×272 RGB 8-bit em streaming reutilizando `bitmapWriteRowRgb` | Zero alocação de heap; escrita exclusiva e retorno `-2` se falhar ao remover PNG parcial |
| `pbp.c` | Validar cabeçalho/offsets PBP, calcular `gameid`, ler `DISC_ID` e criar `PSCM.DAT` | Alocar buffer por chamada; fechar descritores em `cleanup`; retorno `-2` em falha de remoção |
| `sfo.c` | Validar cabeçalho, índices, chaves, valores e capacidades antes de copiar ou montar SFO | Aceitar `TITLE` com `\0` no padding (`ERR-002`) e leitura limitada pós-SFO (20 B) |
| `logger.c` | Append com loop de escrita curta, `klog_error` com fallback `ef0:/ms0:`, `klog_debug_write` controlado por `debug_log_enabled` com truncamento + `\n` | `kprintf` usa buffer local (sem data race); `klog_error` independe de `DebugLog` |
| `kalloc.c` | Wrapper de partição de memória do kernel PSP | Cada alocação deve ser liberada exatamente uma vez |
| `minIni.c` / `minGlue.h` | Leitura de opções de `prxshot.ini` | Somente leitura (`INI_READONLY`), sem ponto flutuante (`INI_NOFLOAT`) |

---

## 🔒 Invariantes do Repositório

1. O código-fonte do plugin permanece na raiz para compatibilidade direta com o `Makefile` e o PSPSDK.
2. Qualquer alteração em módulos C deve manter `make -f tests/Makefile test`, `sanitize` e `make` (com `test -z "$(psp-nm -u prxshot.elf)"`) passando sem warnings.
3. Artefatos gerados (`*.o`, `exports.c`, `prxshot.elf`, `prxshot.prx`, `tests/build*`) não são versionados.
