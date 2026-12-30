# Estado da tarefa

- Objetivo: elaborar especificação para correções e melhorias do ShadowShot.
- Estado: implementação em andamento; T1 a T6 concluídas com testes host e build PSP. A validação do conteúdo SFO permanece pendente.
- Decisões: confiabilidade primeiro; testes locais em C com stubs, build PSPSDK e roteiro manual no PSP confirmados pelo usuário. Preservar BMP e organização; comportamentos de falha permanecem hipóteses.
- Próximo passo: implementar T7 e validar a estrutura SFO. O GCC MinGW não possui bibliotecas dos sanitizers.
