# ShadowShot

Fork focado em confiabilidade do [PRXShot](https://github.com/codestation/prxshot), plugin de captura de tela para PSP criado por codestation. O histórico e os créditos originais estão no repositório upstream e em [readme.txt](./readme.txt).

Consulte [COPYING.txt](./COPYING.txt) para a licença (GPLv3+).

## Principais melhorias

- **Captura e escrita transacionais (BMP e PNG):** validação de formato de pixel (565, 5551, 4444 e 8888) e largura real do framebuffer (≥ 480 px), escrita exclusiva com retentativa para escrita parcial, limpeza de arquivo parcial em erro (retorno `-2` quando remoção falha) e liberação garantida de memória.
- **Formato PNG opcional (`ScreenshotFormat = PNG`):** encoder PNG RGB 8-bit `480×272` em streaming (`stored DEFLATE` + CRC-32 + Adler-32), sem dependências externas e sem alocação de heap de 391 KB (mantém `BMP` como padrão; atualmente gera `392045 B`).
- **Timestamp em nomes (`%t`):** suporte a `%t` (`AAAAMMDD_HHMMSS` via `sceRtcGetCurrentClockLocalTime`) em `ScreenshotName`, com fallback automático para `%s/pic_%04d.<ext>` em formato inválido, erro de RTC, overflow ou colisão no mesmo segundo.
- **Diagnóstico em runtime (`DebugLog = 1`):** ativa `kprintf` em `prxshot.ini` sem recompilar o plugin, com buffer local (sem data race), truncamento seguro preservando `\n` e fallback entre `ef0:/prxshot.log` e `ms0:/prxshot.log`. Falhas críticas de remoção são sempre registradas mesmo com `DebugLog = 0`.
- **Feedback visual (`LedFeedback`):** pulso opcional em `SCE_LED_POWER` (1 pulso OK, 3 pulsos erro/log). *Débito conhecido:* no PSP Street (`model=8`, FW `6.60`, ARK-4) o LED Power não apresentou indicação visível ([DEB-TEC-001](./docs/debitos-tecnicos/DEB-TEC-001-led-power-sem-indicacao-psp-street.md)).
- **Metadados PBP/SFO e `PSCM.DAT` robustos:** validação completa de cabeçalhos/offsets/índices/capacidades, recuperação segura de `SCE_KERNEL_ERROR_UNKNOWN_THID` (`0x80020198`), suporte a `TITLE` sem `\0` dentro de `value_size` (`ERR-002`: `ARK_Loader`, `s9xTYLcm_mod`) e leitura limitada de até 20 bytes pós-SFO (`ShadowGBA`).
- **Testes automatizados e CI:** 12 executáveis C99 com stubs (zero warnings em `-Wall -Wextra`), ASan/UBSan em Linux, validadores independentes em Python (`verify_bmp.py` e `verify_png.py`), checagem `psp-nm -u prxshot.elf` e GitHub Actions com `actions/*@v7` (Node.js 24).

## Instalação no PSP

Copie os seguintes arquivos para `ms0:/seplugins/prxshot/` (ou `ef0:/seplugins/prxshot/` no PSP Go):

- `prxshot.prx`
- `prxshot.ini`
- `xmb.sfo`
- `default_icon0.png`

### ARK-4 (`ms0:/seplugins/PLUGINS.TXT`)

```text
vsh, ms0:/seplugins/prxshot/prxshot.prx, on
game, ms0:/seplugins/prxshot/prxshot.prx, on
pops, ms0:/seplugins/prxshot/prxshot.prx, on
```

### CFWs legados (`vsh.txt`, `game.txt`, `pops.txt`)

```text
ms0:/seplugins/prxshot/prxshot.prx 1
```

### Opções em `prxshot.ini`

- `ScreenshotKey`: combinação de botões (padrão `0x800000` = `NOTE`; ex.: `0x000101` = `L + SELECT`, útil no PSP Street).
- `ScreenshotFormat`: `BMP` (padrão) ou `PNG`.
- `ScreenshotName`: padrão `%s/pic_%04d.bmp` (aceita `%t` e/ou `%04d`; valores inválidos usam o padrão).
- `DebugLog`: `0` (padrão) ou `1` para gravar logs de diagnóstico em `prxshot.log`.
- `LedFeedback`: `1` (padrão) ou `0` para desativar o pulso em `SCE_LED_POWER` (ver [DEB-TEC-001](./docs/debitos-tecnicos/DEB-TEC-001-led-power-sem-indicacao-psp-street.md)).
- `XMBClearCache`: mantenha `0` ao usar `category_lite.prx` no VSH para evitar travamentos.
- `CreatePic1`: `1` inclui `PIC1.PNG` no `PSCM.DAT` da pasta de capturas.

As capturas são salvas em `/PSP/SCREENSHOT/<GAME_ID>/` (ou `XMB` no VSH e `PSXXXXXXXX` para homebrews/PBP).

## Compilação e testes

```bash
# Build com PSPSDK instalado
make

# Build na imagem oficial usada pelo CI (shell Unix)
docker run --rm -v "$PWD:/work" -w /work pspdev/pspdev:latest make

# Suíte de testes host (12 executáveis + verify_bmp.py + verify_png.py)
make -f tests/Makefile test

# Sanitizers (AddressSanitizer + UndefinedBehaviorSanitizer em Linux)
make -f tests/Makefile sanitize

# Integridade da documentação
python3 scripts/sync_docs.py --check
```

Consulte [docs/CODE-STRUCTURE.md](./docs/CODE-STRUCTURE.md), [docs/INDEX.md](./docs/INDEX.md) e [docs/roteiro-validacao-psp.md](./docs/roteiro-validacao-psp.md) para arquitetura, débitos e evidências.

## Validação em hardware

Validado em PSP Street / E1000 (`model=8`), firmware `6.60`, ARK-4 (`ms0:/`, `L + SELECT`, `XMBClearCache = 0`):
- **`v0.5.0` (BMP):** **PASS** em VSH (`XMB`), Jogo/ISO (`ULJM05479`), POPS/PS1 (`PS9450B3D2`), Homebrews (`PSA8F0650C` / `ShadowGBA` e `PSB0AF616E` / `s9xTYLcm_mod`) e fallback de `ScreenshotName` inválido.
- **`melhorias-v060` (`PNG` + `%t` + `DebugLog`):** **PASS** em VSH (`XMB`), POPS (`PS9450B3D2`) e Homebrew (`PSA8F0650C` / `ShadowGBA`) — 6 PNGs `480×272` RGB8 válidos (`392045 B`) e `D:\prxshot.log` completo.
- **Débitos abertos:** [DEB-TEC-001](./docs/debitos-tecnicos/DEB-TEC-001-led-power-sem-indicacao-psp-street.md) (LED Power sem indicação visível no PSP Street) e [DEB-TEC-002](./docs/debitos-tecnicos/DEB-TEC-002-pscm-retentativa-eexist.md) (retentativa de `PSCM.DAT` em `EEXIST`).
