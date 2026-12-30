# Especificação: confiabilidade do ShadowShot

## Problem Statement

O plugin captura telas no PSP e organiza imagens por jogo. A inspeção do código encontrou caminhos de erro e entradas que podem causar arquivos incompletos, vazamento de recursos ou acesso fora dos limites; o impacto em hardware ainda precisa ser reproduzido.

## Goals

- Preservar capturas BMP e a organização existente, tornando falhas recuperáveis.
- Definir testes reproduzíveis para formatos de imagem, entradas inválidas e falhas de I/O.

## Out of Scope

| Item | Motivo |
| --- | --- |
| Novos formatos de imagem e interface gráfica | Não necessários para confiabilidade. |
| Alteração da identificação existente de jogos | Preservar diretórios existentes. |

## Assumptions & Open Questions

| Assumption / decision | Chosen default | Rationale | Confirmed? |
| --- | --- | --- | --- |
| Prioridade | Confiabilidade antes de novas funções | Confirmação do usuário | Sim |
| Ambiente | Testes locais em C com stubs do PSP, compilação PSPSDK e roteiro manual no PSP | Confirmação do usuário; disponibilidade de hardware será verificada | Sim |
| Falha de captura | Informar falha ao chamador e tentar remover somente arquivo parcial criado pela tentativa; registrar falha de remoção | Evitar tratar BMP incompleto como sucesso sem prometer sucesso do sistema de arquivos | Não |
| Formato de nome inválido | Usar padrão existente | Evitar interpretação insegura da configuração | Não |

**Open questions:** none - todas as decisões pendentes estão registradas como hipóteses acima.

## User Stories

### P1: Capturar sem perder recursos

Como usuário, quero que cada tentativa termine com sucesso real ou falha recuperável, para continuar usando o jogo.

**Acceptance Criteria**
1. WHEN a captura aloca memória e a consulta do framebuffer falha THEN o plugin SHALL liberar exatamente a alocação obtida e retornar falha. (SHOT-01)
2. IF a abertura ou qualquer escrita do BMP falhar ou for incompleta THEN o plugin SHALL retornar falha e tentar remover somente o arquivo parcial criado pela tentativa, registrando eventual falha de remoção. (SHOT-02)
3. IF o formato de pixel não for 565, 5551, 4444 ou 8888 THEN o plugin SHALL retornar falha sem criar um BMP. (SHOT-03)
4. WHEN uma captura de 480 por 272 pixels usa largura de framebuffer igual ou superior a 480 THEN o plugin SHALL usar a largura retornada para localizar cada linha. (SHOT-04)

**Independent Test**: simular cada falha e os quatro formatos; comparar BMP e pixels com fixtures, incluindo largura 480 e 512, e verificar liberação e retornos.

### P1: Proteger a configuração e os metadados

Como usuário, quero que configurações e arquivos inválidos não corrompam memória ou produzam metadados parciais persistentes.

**Acceptance Criteria**
1. IF ScreenshotName não corresponder ao padrão suportado de diretório, número e extensão BMP ou exceder o caminho disponível THEN o plugin SHALL usar o nome padrão. (SHOT-05)
2. IF um PBP ou SFO estiver truncado ou declarar offsets e tamanhos fora do arquivo ou do buffer disponível THEN o plugin SHALL rejeitar seus metadados sem acessar memória fora dos limites. (SHOT-06)
3. IF a criação de PSCM.DAT falhar após a abertura do destino THEN o plugin SHALL fechar os descritores abertos e tentar remover somente o arquivo parcial criado pela tentativa, registrando eventual falha de remoção. (SHOT-07)
4. WHEN uma tentativa de criação de PSCM.DAT termina THEN o plugin SHALL permitir que uma tentativa posterior obtenha memória válida. (SHOT-08)

**Independent Test**: exercitar configurações longas e formatos inválidos, fixtures truncadas e offsets inválidos, falhas injetadas e duas tentativas consecutivas com stubs de I/O e alocação.

### P2: Verificar compatibilidade

Como mantenedor, quero uma verificação reproduzível da compilação e captura, para detectar regressões.

**Acceptance Criteria**
1. WHEN a suíte de testes locais é executada THEN ela SHALL verificar os cenários SHOT-01 a SHOT-08 sem exigir hardware PSP. (SHOT-09)
2. WHEN o projeto é compilado com PSPSDK THEN o build SHALL produzir prxshot.prx. (SHOT-10)
3. WHEN a validação em PSP estiver disponível THEN o roteiro SHALL verificar captura em VSH, jogo e homebrew e registrar modelo, firmware e resultado. (SHOT-11)

**Independent Test**: executar suíte e build; executar o roteiro em hardware disponível e registrar resultados ou bloqueio.

## Evidências e limites

- `main.c`: `take_shot` libera memória apenas no ramo de framebuffer válido e ignora o retorno de `bitmapWrite`; o comportamento em PSP não foi reproduzido.
- `bitmap.c`: `fixed_write` detecta falha, mas seu retorno é ignorado; conversores usam passo fixo de 512 e o switch não rejeita formatos desconhecidos.
- `main.c`: `sprintf` usa `ScreenshotName` como formato e buffers de tamanho fixo; nomes inválidos precisam de testes de limites.
- `sfo.c` e `pbp.c`: leituras e offsets são usados sem validação suficiente; `write_pbp` tem retornos antecipados após criar o destino e libera o buffer global sem zerar o ponteiro. Cenários concretos devem ser confirmados com fixtures.
- `docs/CODE-STRUCTURE.md` descreve uma árvore genérica que não corresponde à raiz C deste projeto; atualizar o mapa é uma melhoria documental separada.

## Requirement Traceability

| Requirement ID | Story | Phase | Status |
| --- | --- | --- | --- |
| SHOT-01 | Captura | Design | Pending |
| SHOT-02 | Captura | Design | Pending |
| SHOT-03 | Captura | Design | Pending |
| SHOT-04 | Captura | Design | Pending |
| SHOT-05 | Configuração | Design | Pending |
| SHOT-06 | Metadados | Design | Pending |
| SHOT-07 | Metadados | Design | Pending |
| SHOT-08 | Metadados | Design | Pending |
| SHOT-09 | Verificação | Design | Pending |
| SHOT-10 | Verificação | Design | Pending |
| SHOT-11 | Verificação | Design | Pending |

## Coverage (Join)

| Surface Route / Interface | Requirement IDs |
| --- | --- |
| Atalho de captura e arquivo BMP | SHOT-01, SHOT-02, SHOT-03, SHOT-04 |
| Configuração ScreenshotName | SHOT-05 |
| PBP/SFO e PSCM.DAT | SHOT-06, SHOT-07, SHOT-08 |
| Testes, compilação e PSP | SHOT-09, SHOT-10, SHOT-11 |

## Success Criteria

- Critérios SHOT-01 a SHOT-10 demonstrados por testes e build.
- SHOT-11 registrado com evidência de dispositivo ou explicitamente bloqueado por ausência de hardware.
