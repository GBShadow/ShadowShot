# Estado da tarefa

- Objetivo: implementar e verificar a especificação de confiabilidade do ShadowShot, incluindo validação no PSP físico (`SHOT-11`).
- Estado: `sfo.c` corrigido após teste nos 10 `EBOOT.PBP` reais do PSP (`ERR-002`: `ARK_Loader` e `s9xTYLcm_mod` tinham `TITLE` sem `\0` dentro de `value_size`). Build PSP atualizado (`prxshot.prx`, 20370 bytes, zero warnings, zero símbolos indefinidos) e suíte ASan/UBSan (11/11 + `verify_bmp.py`) aprovados. Plugin instalado em `D:\SEPLUGINS\prxshot\` com backup `D:\SEPLUGINS\PLUGINS.TXT.bak`, ativado em `vsh`, `game` e `pops`, `ScreenshotKey = 0x000101` (`L + SELECT`) e `XMBClearCache = 0`.
- Decisões: manter `XMBClearCache = 0` por causa do `category_lite.prx` ativo no VSH; não alterar `prxshot.ini` padrão do repositório (`0x800000`).
- Próximo passo: usuário desconectar USB, reiniciar o VSH/PSP, executar capturas com `L + SELECT` (VSH, ISO/jogo, homebrew e POPS) e reconectar para validarmos os BMPs, `PSCM.DAT`, IDs gerados e eventuais logs.
