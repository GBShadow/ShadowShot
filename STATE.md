# Estado da tarefa

- Objetivo: implementar e verificar a especificação de confiabilidade do ShadowShot.
- Estado: T1 a T11 concluídas; T12 concluída no escopo automatizável (suíte host 9/9, sanitizers Linux ASan/UBSan 9/9, build PSP limpo `prxshot.prx` com 19906 bytes e zero warnings, verificação independente com sensor de mutação 9/9). Apenas `SHOT-11` (hardware PSP físico) permanece bloqueado por ausência de dispositivo.
- Decisões: confiabilidade primeiro; testes locais em C com stubs, build PSPSDK e roteiro manual no PSP confirmados pelo usuário. Preservar BMP e organização. Manter `pbp_thread_id` quando `sceKernelReferThreadStatus` falha para evitar concorrência sobre `PSCM.DAT`.
- Limites: sem `ms0:` e `ef0:` graváveis, a falha de remoção não tem registro persistente nem sinalização visível (retentativa periódica a cada 50 ticks no loop principal). Identificadores antigos podiam depender de memória não inicializada além dos 20 bytes pós-SFO e não são integralmente reconstruíveis; validação com SHA-1 real e diretórios históricos depende de fixtures reais ou PSP físico.
- Próximo passo: executar o roteiro `docs/roteiro-validacao-psp.md` quando houver um PSP físico disponível e comparar identificadores de homebrew com diretórios históricos.
