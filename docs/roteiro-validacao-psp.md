# Roteiro de validação no PSP

## Preparação

- Compilar `prxshot.prx` com o PSPSDK e registrar a revisão do Git e a versão da ferramenta.
- Instalar o plugin e os arquivos necessários conforme `readme.txt`; habilitá-lo em VSH e jogo.
- Registrar modelo do PSP, firmware/CFW, tipo de armazenamento e opções alteradas de `prxshot.ini`.
- Reservar espaço para as capturas e manter cópia das imagens anteriores.

## Cenários

Em cada cenário, pressionar a combinação configurada, verificar que o sistema continua responsivo e abrir o BMP no PSP ou em um computador. Registrar caminho, dimensões 480 × 272, orientação, cores e resultado. Repetir a captura e verificar que o arquivo anterior permanece intacto.

1. **VSH:** capturar a tela do menu, verificar diretório XMB e, quando aplicável, sua apresentação no visualizador de imagens.
2. **Jogo:** capturar um jogo em execução, verificar diretório do jogo e o retorno ao jogo após a captura.
3. **Homebrew:** capturar um homebrew em execução e verificar o diretório; quando houver uma instalação anterior, comparar o identificador com o diretório histórico sem apagar nenhuma imagem.
4. **Configuração:** repetir com um `ScreenshotName` válido e outro inválido; verificar o uso do padrão para o inválido. Restaurar a configuração original após o ensaio.
5. **Falha de armazenamento:** em ambiente de teste controlado, tornar o destino indisponível e tentar uma captura; restaurar o acesso e testar novamente. Registrar arquivos parciais e erros observados sem concluir que a remoção é garantida quando o armazenamento a recusa.

## Registro

| Campo | Resultado |
| --- | --- |
| Data, responsável e revisão | 2027-01-01 · sessão local · commit `49aa618` / `78b7b3d` |
| Modelo, firmware/CFW e armazenamento | PSP Street / E1000 (`model=8`), FW `6.60` (`devkit=0x06060010`), ARK-4 (`PLUGINS.TXT`), `ms0:/` |
| Build PSPSDK e opções relevantes | `pspdev/pspdev:latest`, `prxshot.prx` 20370 B (zero warnings, zero símbolos indefinidos); `vsh`, `game`, `pops`; `ScreenshotKey = 0x000101` (`L + SELECT`), `XMBClearCache = 0` |
| VSH | **PASS** — `XMB`: `pic_0000.bmp` (`480×272×24`, 391734 B, 914 cores amostradas, 985 não-nulas) + `PSCM.DAT` válido (13589 B, `default_icon0.png` 13313 B, `TITLE='XMB\0'`) |
| Jogo e identificação | **PASS** — `ULJM05479` (*Yu-Gi-Oh! 5D's Tag Force 4*): `pic_0000.bmp` a `pic_0003.bmp` (4× `480×272×24`, 391734 B, 127–685 cores únicas amostradas) + `PSCM.DAT` válido (27662 B, `ICON0.PNG` válido, 3 pares SFO) |
| Homebrew e comparação com diretório anterior | **PASS** — `ShadowGBA` → `PSA8F0650C` (`pic_0000.bmp`, 198 cores; `PSCM.DAT` 13631 B, `TITLE='ShadowGBA\0'`, bytes pós-SFO preservados) e `s9xTYLcm_mod` → `PSB0AF616E` (`pic_0000.bmp`, 37 cores; `PSCM.DAT` 10910 B, `TITLE='Snes9xTYLcm Mod 180404\0'`, `value_size` ajustado de 22 para 23 conforme `ERR-002`). Ambos os IDs idênticos aos previstos no host |
| POPS (PS1) | **PASS** — `SLUS01476` (*Capcom vs. SNK - Millennium Fight 2000 Pro*) → `PS9450B3D2`: `pic_0000.bmp` (`480×272×24`, 391734 B, 363 cores amostradas) + `PSCM.DAT` válido (16400 B, `ICON0.PNG` válido, 3 pares SFO). ID idêntico ao previsto no host |
| Configuração e recuperação de falha | **PASS** (`ScreenshotName` inválido `%s/invalido_%x_%04d.bmp` gerou fallback `XMB/pic_0001.bmp`: `480×272×24`, 391734 B, 918 cores amostradas, 991 não-nulas, preservando `pic_0000.bmp`); `ScreenshotKey = 0x000101` funcionou em todos os modos; nenhum `D:\prxshot.log` gerado. Falha forçada de armazenamento no PSP não executada fisicamente (coberta por testes host) |
| Evidências, limitações e eventuais bloqueios | **9 BMPs e 5 `PSCM.DAT` válidos** inspecionados diretamente em `D:\PSP\SCREENSHOT\` antes da limpeza final. Sem diretórios históricos anteriores no cartão para comparação legada |


## Validação física `melhorias-v060` (2027-01-01)

- **Dispositivo:** PSP Street / E1000 (`model=8`), FW `6.60`, ARK-4 (`ms0:/`).
- **Configuração:** `prxshot.prx` (`31678 B`, commit `40bdd43`), `LedFeedback = 1`, `DebugLog = 1`, `ScreenshotFormat = PNG`, `ScreenshotName = %s/shot_%t.png`, `ScreenshotKey = 0x000101`.
- **Resultados verificados em `D:\PSP\SCREENSHOT\` e `D:\prxshot.log`:**
  - `ScreenshotFormat = PNG` + `%t`: **PASS** — 6 arquivos PNG válidos (`480×272` RGB8, `392045 B`, CRCs/zlib `IDAT`/`IEND` íntegros):
    - `XMB/shot_20270101_151206.png`, `151458`, `151505`, `151518` (427–464 cores amostradas, 438–478 não-nulas)
    - `PS9450B3D2/shot_20270101_151314.png` (98 cores amostradas, 509 não-nulas)
    - `PSA8F0650C/shot_20270101_151427.png` (157 cores amostradas, 510 não-nulas)
  - `DebugLog = 1`: **PASS** — `D:\prxshot.log` registrou inicialização, hooks, `gameid` (`PS9450B3D2`, `PSA8F0650C`), `Screenshot OK` e criação de `PSCM.DAT`.
  - `LedFeedback = 1` (LED Power): **não ocorreu indicação visual no PSP Street** → registrado como débito técnico **`DEB-TEC-001`**.
  - Achado adicional em `D:\prxshot.log`: `Failed to create ms0:/PSP/SCREENSHOT/XMB/PSCM.DAT: 80010011` (`EEXIST`) em capturas subsequentes após reinício do VSH → registrado como débito técnico **`DEB-TEC-002`**.
