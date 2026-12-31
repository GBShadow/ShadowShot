# Estado da tarefa

- Objetivo: implementar e verificar a especificação de confiabilidade do ShadowShot.
- Estado: todo o escopo possível sem PSP físico está concluído (T1 a T12 automatizável, CI expandido, inspeção binária ELF/PRX, `minIni` real, SHA-1 real, validador BMP independente, `.gitignore` e `docs/CODE-STRUCTURE.md`). Apenas `SHOT-11` (hardware PSP físico) permanece bloqueado por ausência de dispositivo.
- Decisões: confiabilidade primeiro; testes locais em C com stubs, build PSPSDK e roteiro manual no PSP confirmados pelo usuário. Preservar BMP e organização. Manter `pbp_thread_id` quando `sceKernelReferThreadStatus` falha para evitar concorrência sobre `PSCM.DAT`.
- Limites: sem `ms0:` e `ef0:` graváveis, a falha de remoção não tem registro persistente nem sinalização visível (retentativa periódica a cada 50 ticks no loop principal). Em escrita parcial seguida de retry, `O_APPEND` pode reanexar a mensagem completa após o fragmento. Identificadores antigos podiam depender de memória não inicializada além dos 20 bytes pós-SFO e não são integralmente reconstruíveis; validação com PBPs históricos reais depende de arquivos locais ou PSP físico.
- Próximo passo: executar o roteiro `docs/roteiro-validacao-psp.md` quando houver um PSP físico disponível (ou validar PBPs de homebrew reais localmente, se fornecidos).
