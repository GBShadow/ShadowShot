# Estado da tarefa

- Objetivo: implementar e verificar a especificação de confiabilidade do ShadowShot, incluindo validação no PSP físico (`SHOT-11`).
- Estado: implementação, testes host (11/11 + `verify_bmp.py`), ASan/UBSan (11/11 + `verify_bmp.py`), build PSP limpo (`prxshot.prx`, 20370 B, zero warnings, zero símbolos indefinidos), correção `ERR-002` (`sfo.c`) e validação física em PSP Street (`model=8`, FW `6.60`, ARK-4) concluídas para **Jogo/ISO (`ULJM05479`)**, **Homebrew (`ShadowGBA` → `PSA8F0650C`)** e **POPS/PS1 (`SLUS01476` → `PS9450B3D2`)**.
- Evidências em `D:\PSP\SCREENSHOT\`: 6 BMPs válidos (`480×272×24`, 391734 B, pixels não-nulos/variados), 3 `PSCM.DAT` válidos com `ICON0.PNG` PNG real e 3 pares SFO (`TITLE` NUL-terminado), nenhum `D:\prxshot.log`. IDs `PSA8F0650C` e `PS9450B3D2` bateram exatamente com os previstos no host.
- Pendências opcionais: não foi encontrado diretório `XMB` (VSH) nem captura de `s9xTYLcm_mod` no cartão; ensaio de `ScreenshotName` inválido e falha real de armazenamento no PSP não foram executados fisicamente (cobertos por testes host).
- Próximo passo: se o usuário quiser fechar VSH (`XMB`) e `s9xTYLcm_mod` em hardware, capturar e reconectar; caso contrário, a entrega está pronta.
