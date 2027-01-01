# Estado da tarefa

- Objetivo: implementar, verificar e validar fisicamente `melhorias-v060` (`DebugLog`, `LedFeedback`, `UNKNOWN_THID`, `%t`, `PNG` opcional, `ERR-002` ponta a ponta, zero warnings host e CI `actions/*@v7`).
- Estado: **concluído com 2 débitos técnicos registrados**.
  - Host, ASan/UBSan Linux (12/12 + `verify_bmp.py` + `verify_png.py`, zero warnings), build PSP (zero warnings, zero símbolos indefinidos), Verifier independente (`PASS`, 10/10 mutações) e CI remoto (`53178377797`, `actions/*@v7`, sem avisos Node 20) aprovados.
  - Validação física no PSP Street (`model=8`, FW `6.60`, ARK-4): `PNG` + `%t` (6 PNGs `480×272` RGB8 válidos, `392045 B`) e `DebugLog = 1` (`D:\prxshot.log`) aprovados.
- Débitos abertos:
  - `DEB-TEC-001` (média): LED Power (`sceSysconCtrlLED(SCE_LED_POWER, ...)`) sem indicação visível no PSP Street.
  - `DEB-TEC-002` (baixa): `pbp_thread` retenta criar `PSCM.DAT` existente (`0x80010011` / `EEXIST`) em capturas subsequentes no VSH.
- Próximo passo: decidir se deseja publicar tag/release `v0.6.0` ou atacar `DEB-TEC-001` / `DEB-TEC-002` antes.
