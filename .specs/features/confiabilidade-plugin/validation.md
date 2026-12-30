# Validação: confiabilidade do ShadowShot

**Result**: FAIL  
**Data:** 2026-12-30  
**Escopo independente:** `51ffa30..35ebe4f`; o estado posterior, inclusive mudanças de sanitizer relatadas pelo implementador, não integra esta execução.  
**Spec:** `.specs/features/confiabilidade-plugin/spec.md`.

## Lacunas priorizadas e tarefas de correção

1. **Maior — falha de remoção PSCM não exercitada de ponta a ponta (SHOT-07 e SHOT-09).** `tests/test_pbp_write.c:55` implementa remoção sempre bem-sucedida. Alterar `pbp.c:269` para devolver -1 em vez de -2 quando a remoção falha não fez nenhum teste falhar. `tests/test_loop.c:48` fornece -2 por stub, sem testar o caminho real entre `write_pbp` e o registro. Adicionar falha de remoção no I/O simulado, exigir -2 e combinar o produtor real com o registro, verificando o conteúdo do log.
2. **Maior — cobertura de integração incompleta (SHOT-06, SHOT-07 e SHOT-09).** `tests/test_pbp_write.c:20` substitui `read_sfo`; `tests/test_pbp_write.c:59` usa apenas VSH e `eboot == NULL`, sem exercitar criação real a partir de PBP de homebrew ou SFO de jogo. `tests/test_loop.c:17` e `tests/test_loop.c:18` também substituem geração de nome e captura. Criar fixtures PBP/SFO independentes e exercitar os ramos reais de VSH, jogo e homebrew, incluindo falhas e arquivo final.
3. **Maior — compatibilidade histórica do identificador ainda sem demonstração.** `sfo.c:61` agora preserva até 128 bytes disponíveis a partir do título, e `tests/test_sfo.c:40` verifica um byte adicional não nulo. Entretanto `pbp.c:86` e `pbp.c:92`, que geram o identificador efetivo, não são verificados contra a implementação anterior com uma fixture representativa e ID esperado; `tests/test_pbp_write.c:11` substitui SHA-1. Comparar IDs e diretórios antigo e novo com fixtures representativas; PSP físico também pode fornecer evidência. Não se afirma regressão demonstrada.
4. **Maior — registro não é garantido se o caminho de log não estiver disponível.** `logger.h:27` fixa `ms0:/prxshot.log`; `logger.c:30` retorna sem registrar se a abertura falha, e `main.c:224` e `main.c:385` ignoram esse retorno. Em PSP Go usando `ef0:` sem `ms0:` acessível, o código tenta gravar, mas não registra o evento. Avaliar destino e falha de log no caminho real e demonstrar como a falha será observável, sem prometer escrita quando o armazenamento não a permite.
5. **Maior — erro ao consultar estado de thread não tem recuperação testada.** `main.c:395` retorna sem limpar `pbp_thread_id` se `sceKernelReferThreadStatus` falhar; chamadas posteriores repetem a consulta, sem tentativa de criar PSCM enquanto o erro persistir. `tests/test_loop.c:27` sempre retorna sucesso nessa consulta. Exercitar erro transitório e persistente e definir comportamento de recuperação seguro.

## Critérios de aceitação

| Critério | Evidência | Resultado |
| --- | --- | --- |
| SHOT-01 | `tests/test_capture.c:27`: falha de framebuffer e liberação das duas modalidades. | PASS local |
| SHOT-02 | `tests/test_bitmap.c:73` a `tests/test_bitmap.c:86`; `tests/test_loop.c:51`: erro de remoção simulado e tentativa de log por stub. Persistência do log depende de `logger.c:30`. | PARCIAL |
| SHOT-03 | `tests/test_bitmap.c:72`: formato inválido retorna falha e não cria BMP. | PASS local |
| SHOT-04 | `tests/test_bitmap.c:39` e `tests/test_bitmap.c:87`: quatro formatos e strides 480/512. | PASS local |
| SHOT-05 | `tests/test_filename.c:16` a `tests/test_filename.c:30`: padrões inválidos e limites. | PASS local |
| SHOT-06 | `tests/test_pbp_header.c:47` e `tests/test_sfo.c:31`: limites e dados inválidos; integração PBP/SFO real permanece sem cobertura. | PARCIAL |
| SHOT-07 | `tests/test_pbp_write.c:59`: sucesso e falhas VSH; remoção recusada e outros modos não testados; sensor sobre retorno de remoção sobreviveu. | FAIL |
| SHOT-08 | `tests/test_pbp_write.c:70`: chamadas sucessivas e interleaving com alocador instrumentado. | PASS local, ramo VSH |
| SHOT-09 | `tests/Makefile:7`: sete executáveis passaram, mas lacunas de SHOT-02, 06 e 07 persistem. | FAIL |
| SHOT-10 | Build limpo em imagem `pspdev/pspdev:latest` produziu `prxshot.prx` não vazio. | PASS |
| SHOT-11 | `docs/roteiro-validacao-psp.md:12`: cenários VSH, jogo e homebrew; `docs/roteiro-validacao-psp.md:25` exige modelo e firmware. Dispositivo indisponível. | Roteiro PASS; execução bloqueada |

## Gates e sensor

- `mingw32-make -f tests/Makefile test`: sete executáveis aprovados em cópia isolada; antes da feature não havia suíte configurada.
- `docker run --rm --mount type=bind,... -w /work pspdev/pspdev:latest sh -c 'make clean && make && test -s prxshot.prx'`: aprovado em cópia após restaurar mutações. PSP físico indisponível. Sanitizers não foram executados nesta cópia; o implementador relatou execução posterior em Linux com alvo expandido, fora do escopo desta verificação independente.
- Sensor em `35ebe4f`: **4/5 detectadas, 1 sobreviveu**. Mascarar falha da thread, impedir o retry, omitir o log do BMP e reduzir cópia dos bytes do título fizeram testes falharem. Alterar retorno -2 para -1 quando a remoção de PSCM falha passou a suíte completa.
- O sensor anterior em `9cd8b7c` também teve 4/5 mutações detectadas; mascarar falha da thread sobreviveu então. A mutação equivalente foi detectada no estado atual graças ao novo teste.
- O `git status --porcelain` real antes e depois do sensor atual foi idêntico; as mutações foram restauradas na cópia. Cópia atual: `C:\Users\timao\AppData\Local\Temp\shadowshot-reverify-a7626e31d70e44a4ae58fc8fb44de63c`. A cópia anterior permanece em `C:\Users\timao\AppData\Local\Temp\shadowshot-verify-c6955831521f460c9c8c0e890b976d66`: a tentativa de exclusão recursiva foi rejeitada pela ferramenta com a única razão textual `blocked by policy`, sem explicação mais específica.
- T12 permanece parcial. Corrigir as lacunas e executar nova verificação independente antes de declarar conclusão.

## Atualização posterior: teste de remoção PSCM

O commit `1e29e1b` acrescentou em `tests/test_pbp_write.c:69` a injeção de remoção recusada e a asserção de retorno -2. Copiei esse arquivo atualizado para a cópia isolada, rodei novamente os sete executáveis com sucesso e repeti a mutação `pbp.c:269` de -2 para -1: **detectada** por `test_pbp_write`. O relatório acima descreve o snapshot `35ebe4f`; nesse novo recorte, as cinco mutações foram detectadas, com a última reexecutada após a alteração de teste. A ligação de ponta a ponta entre `write_pbp` real e o registrador continua sem teste; as demais lacunas continuam abertas. O commit `e956c07` amplia o alvo sanitizer e não foi executado independentemente nesta verificação. Novos arquivos e mudanças não commitadas surgiram após o início e não foram avaliados.


## Revalidação independente (2026-12-30)

**Result**: `PARTIAL` (automação local e build PSP aprovados; `SHOT-11` bloqueado por ausência de PSP físico).

### Cobertura atualizada pós-correções

- **Lacuna 1 (remoção PSCM ponta a ponta):** fechada. `tests/test_pbp_write.c` vincula `pbp.c`, `logger.c` e `pbp_thread.inc` reais e verifica tanto `-2` (log gravado com `"Failed to remove incomplete PSCM.DAT\n"`) quanto `-3` (ambos os logs indisponíveis).
- **Lacuna 2 (integração PBP/SFO real):** expandida. `tests/test_pbp_integration.c` verifica `ICON0` distinto de `PIC1`, offsets completos (`pic0`/`pic1`/`snd0`/`psp`/`psar`), cabeçalho SFO (`pair_count == 3`, `key_offset == 68`, `value_offset == 100`), falha de leitura/remoção em homebrew (`-2`) e `read_gameid` integrado com `sfo.c` real.
- **Lacuna 3 (compatibilidade histórica do identificador):** `sfo.c` reproduz a leitura limitada de até `sizeof(struct sfo)` (20 bytes) pós-SFO do código original (`51ffa30:sfo.c`) e zera o restante sem ler memória não inicializada. Comparação contra SHA-1 real e diretórios históricos continua pendente de fixtures reais ou PSP físico.
- **Lacuna 4 (fallback e indisponibilidade de logs):** `klog_error` valida `basedir`/`buffer`/`buflen <= 0`, prioriza o prefixo de `basedir`, faz fallback entre `ef0:` e `ms0:`, retenta escrita curta e detecta falha em `sceIoClose`. `main.c` preserva o loop (`-2 -> 0`) e retenta `PENDING_BMP_LOG`/`PENDING_PBP_LOG` a cada 50 ticks. Sem ambos os armazenamentos, não há persistência nem UI visível.
- **Lacuna 5 (`sceKernelReferThreadStatus`):** erro transitório é seguro contra concorrência (mantém `pbp_thread_id` e recupera ao normalizar, coberto por `tests/test_loop.c`). Erro persistente é mantido conservadoramente bloqueando nova thread para evitar corrida sobre `PSCM.DAT`.
- **Correções adicionais aplicadas após a auditoria:** `pbp.c` passou a validar o tamanho de `path` antes de copiar para `pbpname[48]`; `logger.c` passou a rejeitar `!basedir || !buffer || buflen <= 0`; `tests/include/pspkernel.h` passou a incluir `pspiofilemgr.h` (eliminando redefinições conflitantes de `PSP_O_WRONLY`/`PSP_O_CREAT`); `tests/test_capture.c` cobre propagação de `-2` por `take_shot`.

### Gates finais executados

- **Sensor de mutação (cópia isolada):** **9/9 detectadas (0 sobreviventes)** — `pbp.c` retorno `-2 -> -1`, `main.c` ignorar log BMP, `main.c` omitir `PENDING_PBP_LOG`, `main.c` ignorar erro de `sceKernelReferThreadStatus`, `logger.c` remover fallback, `sfo.c` remover leitura pós-SFO, `logger.c` ignorar falha de `sceIoClose`, `main.c` `return -3 -> -2` e `main.c` não limpar `PENDING_BMP_LOG`.
- **Suíte host:** `mingw32-make -f tests/Makefile test` — **9/9 executáveis aprovados** (2026-12-30).
- **Sanitizers Linux:** `make -f tests/Makefile sanitize` em contêiner `pspdev/pspdev:latest` (ASan + UBSan) — **9/9 executáveis aprovados** (2026-12-30).
- **Build PSP limpo:** `docker run --rm --mount "type=bind,source=<raiz>,target=/work" -w /work pspdev/pspdev:latest sh -c 'make clean && make && ls -l prxshot.prx'` — aprovado com zero warnings (`prxshot.prx`, 19906 bytes).
- **PSP físico (`SHOT-11`):** bloqueado por ausência de dispositivo conectado.
