# Tarefas: confiabilidade do ShadowShot

**Estado:** proposta para revisão. Cada tarefa inclui seus testes e um commit convencional local na execução; nenhum commit é feito nesta etapa. Os comandos de teste host abaixo são propostos, ainda não existem.

## Test Coverage Matrix

Fonte: `AGENTS.md`, `Makefile`, CI, spec e escolha do usuário. Não há testes anteriores; cobertura por comportamento, incluindo erros, limites e sucesso.

| Camada | Tipo | Cobertura | Local proposto | Comando |
| --- | --- | --- | --- | --- |
| Captura e BMP | Unitário e integração com stubs | SHOT-01 a SHOT-04, formatos e falhas de I/O | `tests/` | `make -f tests/Makefile test` |
| Configuração | Unitário com stubs | SHOT-05 e limites | `tests/` | `make -f tests/Makefile test` |
| PBP/SFO e PSCM | Unitário e integração com stubs | SHOT-06 a SHOT-08, truncamentos e interleaving | `tests/` | `make -f tests/Makefile test` |
| Plataforma PSP | Build e manual | SHOT-10 e SHOT-11 | CI e roteiro | `make`; roteiro manual |

## Gate Check Commands

| Gate | Comando | Condição |
| --- | --- | --- |
| Host | `make -f tests/Makefile test` | Proposto; implementar T1; sem hardware. |
| Sanitizer | `make -f tests/Makefile sanitize` | Proposto; GCC/Clang com suporte; registrar indisponibilidade. |
| Build PSP | `make` | PSPSDK instalado; alternativa CI documentada: `docker run --rm -v "$PWD:/work" -w /work pspdev/pspdev:latest make` em shell Unix. |
| Manual | roteiro PSP | VSH, jogo e homebrew; registrar bloqueio se não houver dispositivo. |

## Execution Plan

Fases sequenciais; as setas representam dependências diretas. Testes e arquivos de interface necessários pertencem à mesma tarefa de implementação, mesmo quando `Where` indica o módulo principal.

```text
T1 -> T2 -> T3 -> T4 -> T5 -> T6 -> T7 -> T8 -> T9 -> T10 -> T11 -> T12
```

## Task Breakdown

### Phase 1: Base e captura

### T1: Criar execução de testes host
**Status**: Concluída; teste host e propagação de falha verificados. Sanitizers indisponíveis no GCC MinGW instalado (bibliotecas ausentes).
**What**: Criar infraestrutura mínima C99, stubs e teste de fumaça que compile um módulo real, com alvos `test` e `sanitize`.
**Where**: `tests/Makefile`
**Depends on**: None
**Requirement**: SHOT-09
**Done when**: O alvo executa teste com código de produção, falhas retornam status diferente de zero, e instruções de compilação e dependências estão registradas. Não exigir PSP para o alvo host.
**Tests**: integração host; teste de fumaça e verificação de retorno de falha do runner.
**Gate**: Host; Sanitizer quando suportado.

### T2: Validar formatos e escrita BMP
**Status**: Concluída; nove cenários host e compilação PSPSDK aprovados. Retorno -2 distingue falha ao remover arquivo parcial.
**What**: Recusar formato desconhecido antes de criar arquivo e propagar falhas de escrita, fechamento e abertura; remover somente o arquivo criado pela tentativa.
**Where**: `bitmap.c`
**Depends on**: T1
**Requirement**: SHOT-02, SHOT-03
**Done when**: Escrita curta positiva é retomada; zero, erro ou falha de fechamento produz falha; arquivo preexistente nunca é sobrescrito ou removido; remoção recusada é comunicada. Testes cobrem BMP completo e cada falha injetada.
**Tests**: unitário e integração host com stubs de arquivo.
**Gate**: Host e Sanitizer quando suportado.

### T3: Usar largura real do framebuffer
**Status**: Concluída; testes host cobrem quatro formatos com stride 480 e 512 e limite inferior, e build PSP aprovado.
**What**: Passar largura em pixels ao conversor e aplicá-la em cada formato suportado.
**Where**: `bitmap.c`
**Depends on**: T2
**Requirement**: SHOT-04
**Done when**: Fixtures independentes verificam posições e cores dos quatro formatos com stride 480 e 512, cabeçalho e orientação; largura menor que 480 é rejeitada sem leitura fora do buffer.
**Tests**: unitário e integração host com dados de pixel conhecidos.
**Gate**: Host e Sanitizer quando suportado.

### T4: Encerrar corretamente a captura
**Status**: Concluída; nove cenários da função real extraída, incluindo falhas e alocação volátil, e build PSP aprovados.
**What**: Garantir propriedade e liberação da memória em todos os caminhos e propagar falhas do bitmap ao chamador.
**Where**: `main.c`
**Depends on**: T3
**Requirement**: SHOT-01, SHOT-02, SHOT-04
**Done when**: Alocação de partição e volátil são liberadas exatamente uma vez em sucesso e falha de framebuffer; erro do BMP chega ao chamador; teste exercita caminho real de `take_shot`.
**Tests**: integração host com stubs de display, alocação e I/O.
**Gate**: Host e Sanitizer quando suportado.

### Phase 2: Nomes e metadados

### T5: Validar nomes de captura
**Status**: Concluída; sete cenários de nome e build PSP aprovados. O tratamento do nome esgotado no laço continua em T10.
**What**: Validar o modelo configurado e formatar o caminho com capacidade explícita, usando padrão em entrada inválida.
**Where**: `main.c`
**Depends on**: T4
**Requirement**: SHOT-05
**Done when**: Testes cobrem padrão, prefixo/sufixo aceitos, especificadores extras, truncamento da configuração, diretório e saída no limite; se nem o padrão couber, retorna falha sem gravar fora do buffer.
**Tests**: unitário e integração host com configuração e I/O simulados.
**Gate**: Host e Sanitizer quando suportado.

### T6: Validar contêiner PBP
**Status**: Concluída para cabeçalho e limites do contêiner; dez cenários host e build PSP passaram. O conteúdo SFO permanece pendente em T7.
**What**: Verificar cabeçalho, leitura completa e offsets dentro do tamanho real do arquivo antes de acessar o SFO ou imagens.
**Where**: `pbp.c`
**Depends on**: T5
**Requirement**: SHOT-06
**Done when**: PBP válido é aceito; cabeçalho truncado, offsets invertidos, fora do arquivo e tamanhos que excedem o buffer são rejeitados sem acesso inválido; entradas legítimas preservam identificador.
**Tests**: integração host com fixtures e falhas de leitura/seek.
**Gate**: Host e Sanitizer quando suportado.

### T7: Validar estrutura SFO
**Status**: Concluída para entradas verificadas; onze cenários locais e build PSP aprovados. Compatibilidade de IDs de homebrew com metadados históricos não foi verificada em PSP.
**What**: Validar cabeçalho, índices, chaves, valores, terminação e capacidades antes de ler ou copiar dados SFO.
**Where**: `sfo.c`
**Depends on**: T6
**Requirement**: SHOT-06
**Done when**: SFO válido preserva ID e título; fixtures truncadas, offsets fora dos limites, contagens excessivas e strings sem terminador são rejeitadas; testes verificam ausência de acesso fora de limites.
**Tests**: unitário e integração host com fixtures SFO.
**Gate**: Host e Sanitizer quando suportado.

### T8: Tornar PSCM transacional
**Status**: Concluída para o fluxo VSH testado: sucesso, colisão e 17 falhas injetadas; build PSP aprovado. Falhas retornam ao chamador, com código distinto para falha de remoção.
**What**: Centralizar limpeza e validar operações da criação de PSCM, mantendo somente arquivos completos gerados pela tentativa.
**Where**: `pbp.c`
**Depends on**: T7
**Requirement**: SHOT-07
**Done when**: Falhas em abertura de origem, leitura, seek, escrita e fechamento fecham recursos obtidos e tentam remover destino criado; arquivo anterior permanece intacto; sucesso produz cabeçalho e conteúdo coerentes.
**Tests**: integração host com falhas injetadas em cada operação e verificação do arquivo resultante.
**Gate**: Host e Sanitizer quando suportado.

### T9: Garantir propriedade do buffer PBP
**Status**: Concluída; buffers por chamada, duas tentativas consecutivas e interleaving controlado testados; build PSP aprovado.
**What**: Eliminar uso de buffer liberado e estabelecer acesso seguro entre leitura e thread de criação.
**Where**: `pbp.c`
**Depends on**: T8
**Requirement**: SHOT-08
**Done when**: Duas tentativas sucessivas e interleavings controlados não usam memória liberada, não compartilham buffer simultaneamente e liberam cada alocação uma vez; escolhas de sincronização compilam no PSPSDK.
**Tests**: integração host com alocador instrumentado e interleaving determinístico.
**Gate**: Host, Sanitizer quando suportado e Build PSP.

### Phase 3: Integração e evidência

### T10: Integrar o resultado ao laço de captura
**Status**: Concluída; seis cenários de tentativa, esgotamento, falha e retomada passaram; build PSP aprovado.
**What**: Fazer o fluxo principal tratar sucesso, erro, colisão e esgotamento de nomes sem criar metadados para captura malsucedida.
**Where**: `main.c`
**Depends on**: T9
**Requirement**: SHOT-02, SHOT-05, SHOT-09
**Done when**: Testes exercitam tentativa completa e subsequente após falhas; não há sobrescrita de arquivo existente, nome stale nem geração de PSCM após captura malsucedida.
**Tests**: integração host com stubs de controle, display e arquivos.
**Gate**: Host e Sanitizer quando suportado.

### T11: Documentar verificação em PSP
**Status**: Concluída; roteiro inspecionado e índice de documentação verificado. Execução no PSP depende de dispositivo.
**What**: Criar roteiro reproduzível para VSH, jogo e homebrew e registro de evidências.
**Where**: `docs/roteiro-validacao-psp.md`
**Depends on**: T10
**Requirement**: SHOT-11
**Done when**: Roteiro inclui pré-requisitos, captura, verificação de BMP, configurações, modelo, firmware, resultados e campo de bloqueio; inspeção confirma correspondência com a spec.
**Tests**: inspeção direta do roteiro e verificação de integridade do índice de docs.
**Gate**: `python scripts/sync_docs.py --check` e inspeção.

### T12: Executar validação final de build e testes
**Status**: Concluída; suíte host (11/11 + `verify_bmp.py`), sanitizers Linux ASan/UBSan (11/11 + `verify_bmp.py`), build PSP limpo (`prxshot.prx`, 20370 B, zero warnings, zero símbolos indefinidos), verificação independente (sensor 9/9) e validação física no PSP Street (`XMB`, `ULJM05479`, `PS9450B3D2`, `PSA8F0650C`, `PSB0AF616E`) aprovados.
**What**: Executar os gates e registrar resultados concretos, incluindo resultado ou bloqueio do roteiro PSP.
**Where**: `.specs/features/confiabilidade-plugin/validation-evidence.md`
**Depends on**: T11
**Requirement**: SHOT-09, SHOT-10, SHOT-11
**Done when**: Suíte passa com todos os cenários SHOT-01 a SHOT-08; build gera `prxshot.prx`; resultados e versões são registrados; validação em PSP é executada quando disponível ou marcada bloqueada sem declarar PASS em hardware.
**Tests**: suíte completa host, build PSP e roteiro manual quando disponível.
**Gate**: Host, Sanitizer quando suportado, Build PSP e Manual quando disponível.

## Diagram-Definition Cross-Check

| Tarefas | Depends on | Diagrama | Resultado |
| --- | --- | --- | --- |
| T1 | None | início | Compatível |
| T2 a T12 | tarefa imediatamente anterior | seta anterior | Compatível |

## Test Co-location Validation

| Tarefas | Camada | Matriz exige | Testes na tarefa | Resultado |
| --- | --- | --- | --- | --- |
| T1 | Infraestrutura | integração | fumaça e falha | Compatível |
| T2 a T10 | Código do plugin | unitário ou integração host | unitário e/ou integração com stubs | Compatível |
| T11 | Documentação | inspeção | inspeção e índice | Compatível |
| T12 | Plataforma | suíte, build e manual | suíte, build e manual quando disponível | Compatível |

## Rastreabilidade

| Requisito | Tarefas |
| --- | --- |
| SHOT-01 | T4 |
| SHOT-02 | T2, T4, T10 |
| SHOT-03 | T2 |
| SHOT-04 | T3, T4 |
| SHOT-05 | T5, T10 |
| SHOT-06 | T6, T7 |
| SHOT-07 | T8 |
| SHOT-08 | T9 |
| SHOT-09 | T1, T10, T12 |
| SHOT-10 | T9, T12 |
| SHOT-11 | T11, T12 |
