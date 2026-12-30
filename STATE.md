# Estado da tarefa

- Objetivo: elaborar especificação para correções e melhorias do ShadowShot.
- Estado: implementação em andamento; T1 a T11 concluídas com testes host, build PSP e roteiro. Compatibilidade de identificadores históricos de homebrew ainda requer fixtures ou PSP.
- Decisões: confiabilidade primeiro; testes locais em C com stubs, build PSPSDK e roteiro manual no PSP confirmados pelo usuário. Preservar BMP e organização; comportamentos de falha permanecem hipóteses.
- Próximo passo: executar validação final e verificação independente. O GCC MinGW não possui bibliotecas dos sanitizers.
