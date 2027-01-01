# ShadowShot

Fork focado em confiabilidade do [PRXShot](https://github.com/codestation/prxshot), plugin de captura de tela para PSP criado por codestation. O histórico e os créditos originais estão no repositório upstream e em [readme.txt](./readme.txt).

Consulte [COPYING.txt](./COPYING.txt) para a licença (GPLv3+).

## Principais melhorias

- **Captura e escrita BMP seguras:** validação de formato de pixel (565, 5551, 4444 e 8888) e largura real do framebuffer (≥ 480 px), escrita exclusiva com retentativa para escrita parcial, limpeza de arquivo parcial em erro e liberação garantida de memória em todos os caminhos.
- **Metadados PBP/SFO e `PSCM.DAT` transacionais:** validação de cabeçalhos, offsets, índices, chaves, valores e capacidades; buffer alocado por chamada; limpeza de recursos em falha com código distinto quando a remoção é recusada; suporte a `TITLE` sem terminador `\0` dentro de `value_size` (homebrews empacotados como `ARK_Loader` e `s9xTYLcm_mod`) e leitura limitada de até 20 bytes pós-SFO para preservar identificadores.
- **Configuração segura:** `ScreenshotName` inválido ou longo demais recai automaticamente no padrão `%s/pic_%04d.bmp`.
- **Logs resilientes:** fallback automático entre `ef0:/prxshot.log` e `ms0:/prxshot.log`, tratamento de escrita curta/fechamento e retentativa periódica no loop principal quando ambos os armazenamentos falham.
- **Testes automatizados e CI:** suíte host em C99 com stubs, AddressSanitizer/UndefinedBehaviorSanitizer, validação independente de BMP e SHA-1 em Python, e checagem de símbolos indefinidos (`psp-nm -u prxshot.elf`).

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

### Opções úteis em `prxshot.ini`

- `ScreenshotKey`: combinação de botões (padrão `0x800000` = `NOTE`; ex.: `0x000101` = `L + SELECT`, útil no PSP Street).
- `XMBClearCache`: mantenha `0` ao usar `category_lite.prx` no VSH para evitar travamentos.
- `CreatePic1`: `1` inclui `PIC1.PNG` no `PSCM.DAT` da pasta de capturas.
- `ScreenshotName`: padrão `%s/pic_%04d.bmp` (valores inválidos usam o padrão).

As capturas são salvas em `/PSP/SCREENSHOT/<GAME_ID>/pic_XXXX.bmp` (ou `XMB` no VSH e `PSXXXXXXXX` para homebrews/PBP).

## Compilação e testes

```bash
# Build com PSPSDK instalado
make

# Build na imagem oficial usada pelo CI (shell Unix)
docker run --rm -v "$PWD:/work" -w /work pspdev/pspdev:latest make

# Suíte de testes host (11 executáveis + validador BMP em Python)
make -f tests/Makefile test

# Sanitizers (AddressSanitizer + UndefinedBehaviorSanitizer em Linux)
make -f tests/Makefile sanitize

# Integridade da documentação
python3 scripts/sync_docs.py --check
```

Consulte [docs/CODE-STRUCTURE.md](./docs/CODE-STRUCTURE.md) para o mapa de arquivos e [docs/roteiro-validacao-psp.md](./docs/roteiro-validacao-psp.md) para o roteiro e as evidências de validação em hardware.

## Validação em hardware

Validado em PSP Street / E1000 (`model=8`), firmware `6.60`, ARK-4 (`ms0:/`, `L + SELECT`, `XMBClearCache = 0`), nos modos **VSH (`XMB`)**, **Jogo/ISO (`ULJM05479`)**, **POPS/PS1 (`PS9450B3D2` / `SLUS01476`)** e **Homebrews (`PSA8F0650C` / `ShadowGBA` e `PSB0AF616E` / `s9xTYLcm_mod`)**.
