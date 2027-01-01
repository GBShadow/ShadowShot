# Evidências de execução

- Testes locais: `mingw32-make -f tests/Makefile test`, aprovados em 2026-12-30 (11/11 executáveis + validador Python BMP: `bitmap` 18, `verify_bmp.py` 480×272×24 bottom-up e 5 pixels, `capture` 10, `filename` 7, `pbp_header` 11, `sfo` 16, `pbp_write` sucesso + colisão + 17 falhas injetadas + `-2`/`-3` ponta a ponta, `capture loop` 19, `pbp_integration` VSH/UMD/homebrew/PIC1/falhas em todos os modos/`read_gameid`/ID, `logger` append/escrita curta/fallback/guardas/falhas, `minini` lendo `prxshot.ini` real, `sha1_gameid` FIPS + título curto + título pós-SFO conferidos contra `hashlib.sha1`).
- Build PSP e inspeção ELF: `make clean && make` em `pspdev/pspdev:latest`, aprovado com zero warnings; `prxshot.prx` gerado (19906 bytes). `psp-nm -u prxshot.elf` retornou **zero símbolos indefinidos**. `psp-size prxshot.elf`: `text=13805`, `data=8`, `bss=452`, `total=14265`. Maiores frames de stack em `psp-objdump -d`: `getkeystring` (560 B), `generate_gameid` (216 B), `write_pbp` (136 B), `thread_start` (120 B), `check_pbp_thread` (120 B) — folgados para stacks de 4096 B.
- Sanitizers: os 11 executáveis e `verify_bmp.py` passaram com AddressSanitizer e UndefinedBehaviorSanitizer em contêiner Linux `pspdev/pspdev:latest` via `make -f tests/Makefile PYTHON=python3 sanitize`. O GCC MinGW instalado não possui as bibliotecas necessárias.
- Verificação independente: relatório em `.specs/features/confiabilidade-plugin/validation.md`, com sensor de mutação em cópia isolada **9/9 detectadas** (0 sobreviventes).
- CI e higiene: `.github/workflows/build.yml` atualizado com job `test` (`ubuntu-latest`: suíte host, ASan/UBSan e `sync_docs.py --check`) e gate `psp-nm -u prxshot.elf` no job `build`; `.gitignore` criado; `docs/CODE-STRUCTURE.md` atualizado para a estrutura C/MIPS real.
- PSP físico: bloqueado por ausência de dispositivo conectado nesta sessão. O roteiro está em `docs/roteiro-validacao-psp.md`.
- Identificação de homebrew: `sfo.c` preserva até `sizeof(struct sfo)` (20) bytes após o SFO quando presentes no arquivo e zera o restante; `tests/test_sha1_gameid.c` confirma SHA-1 real e endianness little-endian de `*(u32 *)digest` contra `hashlib.sha1` (`PS0CB325C3`, `PS3C9C4ABF`). Comparação com PBPs/diretórios históricos reais e PSP físico continua pendente; bytes historicamente não inicializados não são recuperáveis.
- Registro de falhas: `klog_error` valida ponteiros/tamanho, faz fallback entre `ms0:` e `ef0:`, trata escrita curta e falha de `sceIoClose`; `kprintf` (quando `KPRINTF_ENABLED`) usa fallback via `klog_error`; `main.c` agenda retentativas (`PENDING_BMP_LOG` / `PENDING_PBP_LOG`) a cada 50 ticks. Se ambos os destinos permanecerem indisponíveis, não há registro persistente nem sinalização visível ao usuário.


## Validação física no PSP (2027-01-01)

- **Dispositivo:** PSP Street / E1000 (`model=8`), firmware `6.60` (`devkit=0x06060010`), ARK-4 (`D:\SEPLUGINS\PLUGINS.TXT`), `ms0:/`, `category_lite.prx` ativo no VSH.
- **Instalação:** `D:\SEPLUGINS\prxshot\` (`prxshot.prx` 20370 B com `49aa618` / `ERR-002`, `xmb.sfo`, `default_icon0.png`, `prxshot.ini` com `ScreenshotKey = 0x000101` e `XMBClearCache = 0`), ativado em `vsh`, `game` e `pops` (backup em `D:\SEPLUGINS\PLUGINS.TXT.bak`).
- **Resultados verificados em `D:\PSP\SCREENSHOT\`:**
  - `ULJM05479` (ISO — *Yu-Gi-Oh! 5D's Tag Force 4*): `pic_0000.bmp` a `pic_0003.bmp` (4× `480×272×24`, 391734 B, 127–685 cores únicas amostradas, 828–994 amostras não-nulas) + `PSCM.DAT` válido (27662 B, `ICON0.PNG` válido, `sfo_pairs=3`).
  - `PS9450B3D2` (POPS — `SLUS01476` / *Capcom vs. SNK - Millennium Fight 2000 Pro*): `pic_0000.bmp` (`480×272×24`, 391734 B, 363 cores amostradas, 916 não-nulas) + `PSCM.DAT` válido (16400 B, `ICON0.PNG` válido, `sfo_pairs=3`, `TITLE='Capcom vs. SNK - Millennium Fight 2000 Pro\0'`). ID idêntico ao calculado no host.
  - `PSA8F0650C` (Homebrew — `ShadowGBA`): `pic_0000.bmp` (`480×272×24`, 391734 B, 198 cores amostradas, 858 não-nulas) + `PSCM.DAT` válido (13631 B, `ICON0.PNG` válido, `sfo_pairs=3`, `TITLE='ShadowGBA\0'`). ID idêntico ao calculado no host com os bytes pós-SFO.
  - Log: nenhum `D:\prxshot.log` criado.
- **Lacunas não evidenciadas em disco:** nenhum diretório `XMB` (VSH) em `D:\PSP\SCREENSHOT\` ou `D:\PICTURE\`; `s9xTYLcm_mod` não foi capturado (validado no host em `ERR-002`); ensaios de `ScreenshotName` inválido e falha de armazenamento no PSP não executados fisicamente.

### Segunda passada no PSP (VSH `XMB` e `s9xTYLcm_mod`)

- `XMB` (VSH): `pic_0000.bmp` (`480×272×24`, 391734 B, 914 cores únicas amostradas, 985 não-nulas) + `PSCM.DAT` válido (13589 B, `default_icon0.png` 13313 B, `sfo_pairs=3`, `TITLE='XMB\0'`).
- `PSB0AF616E` (Homebrew — `s9xTYLcm_mod`): `pic_0000.bmp` (`480×272×24`, 391734 B, 37 cores únicas amostradas, 110 não-nulas) + `PSCM.DAT` válido (10910 B, `ICON0.PNG` válido 10634 B, `sfo_pairs=3`, `TITLE='Snes9xTYLcm Mod 180404\0'` com `value_size=23` ajustado de 22 conforme `ERR-002`). ID idêntico ao previsto no host.
- Total verificado em `D:\PSP\SCREENSHOT\`: **9 BMPs válidos + 5 `PSCM.DAT` válidos** (incluindo fallback `XMB/pic_0001.bmp` com `ScreenshotName = %s/invalido_%x_%04d.bmp`, `480×272×24`, 391734 B, 918 cores amostradas, 991 não-nulas), nenhum `D:\prxshot.log`. Ensaio de falha forçada de armazenamento permanece coberto apenas pela suíte host. Após a validação, `prxshot.ini` foi restaurado para `%s/pic_%04d.bmp` e as capturas de teste/`PLUGINS.TXT.bak` foram removidas do cartão.
