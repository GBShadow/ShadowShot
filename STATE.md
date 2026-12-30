# Estado da tarefa

- Objetivo: elaborar especificação para correções e melhorias do ShadowShot.
- Estado: implementação em andamento; T1 a T10 concluídas com testes host e build PSP. Compatibilidade de identificadores históricos de homebrew ainda requer fixtures ou PSP.
- Decisões: confiabilidade primeiro; testes locais em C com stubs, build PSPSDK e roteiro manual no PSP confirmados pelo usuário. Preservar BMP e organização; comportamentos de falha permanecem hipóteses.
- Próximo passo: preparar roteiro PSP e executar validação final. O GCC MinGW não possui bibliotecas dos sanitizers.
