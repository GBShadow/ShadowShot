# Estado da tarefa

- Objetivo: implementar e verificar a especificação de confiabilidade do ShadowShot, incluindo validação no PSP físico (`SHOT-11`).
- Estado: **concluído**. T1 a T12 concluídas, `ERR-002` corrigido e validado em hardware real, suíte host (11/11 + `verify_bmp.py`), ASan/UBSan (11/11 + `verify_bmp.py`), build PSP limpo (`prxshot.prx`, 20370 B, zero warnings, zero símbolos indefinidos), CI atualizado e validação física no PSP Street (`model=8`, FW `6.60`, ARK-4) aprovada em todos os 5 modos: `XMB` (VSH), `ULJM05479` (ISO), `PS9450B3D2` (POPS/PS1), `PSA8F0650C` (`ShadowGBA`, bytes pós-SFO) e `PSB0AF616E` (`s9xTYLcm_mod`, `ERR-002` `value_size` 22→23).
- Evidências em `D:\PSP\SCREENSHOT\`: 8 BMPs válidos (`480×272×24`, 391734 B), 5 `PSCM.DAT` válidos com `ICON0.PNG` real e 3 pares SFO NUL-terminados, nenhum `D:\prxshot.log`. Todos os IDs reais bateram exatamente com os previstos no host.
- Limites conhecidos: ensaios de `ScreenshotName` inválido e falha forçada de armazenamento foram cobertos apenas na suíte host (não executados destrutivamente no cartão do usuário); sem diretórios históricos anteriores no cartão para comparação legada.
- Próximo passo: nenhum obrigatório. A especificação está encerrada.
