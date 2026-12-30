# Estado da tarefa

- Objetivo: elaborar especificação para correções e melhorias do ShadowShot.
- Estado: implementação em andamento; T1 a T11 concluídas, T12 parcial. Suíte host, sanitizers em Linux e build PSP passaram; validação física bloqueada. Compatibilidade de identificadores históricos de homebrew ainda requer fixtures ou PSP.
- Decisões: confiabilidade primeiro; testes locais em C com stubs, build PSPSDK e roteiro manual no PSP confirmados pelo usuário. Preservar BMP e organização; comportamentos de falha permanecem hipóteses.
- Próximo passo: concluir verificação independente por requisito e corrigir lacunas restantes.
