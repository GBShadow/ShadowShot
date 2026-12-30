# Desenho: confiabilidade do ShadowShot

**Spec:** [spec.md](spec.md)  
**Estado:** proposta para as tarefas; detalhes de comportamento não confirmados continuam como hipóteses na spec.

## Abordagem

Reforçar os módulos existentes em C99, mantendo a API de PSP na borda. A suíte host compila código de produção com cabeçalhos e stubs de PSP controláveis; não substitui teste de hardware. Os stubs registram descritores, alocações, escritas e remoções, e permitem injetar leituras e escritas curtas e erros. Os testes verificam resultados observáveis, conteúdo e limites, não apenas chamadas internas.

Alternativas consideradas: executar tudo no PSP daria maior fidelidade, mas dificultaria injetar erros e repetir testes; reescrever o plugin em novas camadas ampliaria o risco. A abordagem escolhida preserva os módulos e combina simulação com compilação e teste reais.

## Componentes e contratos

| Componente | Responsabilidade proposta |
| --- | --- |
| Captura em `main.c` | Liberar a alocação correspondente em todos os retornos; propagar erro do bitmap; usar a largura obtida do display. |
| BMP em `bitmap.c` | Validar formato e largura antes de abrir; serializar os quatro formatos com stride informado; tratar escritas curtas, zero, erro e fechamento. Criar sem sobrescrever arquivo existente e remover somente arquivo criado pela tentativa. |
| Nomes em `main.c` | Validar o formato configurado antes de usá-lo e formatar com capacidade explícita. Preservar padrão e numeração; recusar diretório que não caiba mesmo no padrão. |
| Leitura PBP/SFO em `pbp.c` e `sfo.c` | Validar tamanho real, cabeçalho, offsets, contagens, campos e limites do buffer antes de acessos; leituras curtas retornam erro. Não confiar em tamanho assinado derivado de offsets. |
| Criação de PSCM em `pbp.c` | Um único caminho de limpeza para descritores e buffer; remover apenas arquivo criado nesta tentativa; validar cada leitura, cópia, seek, escrita e fechamento; permitir repetição. |
| Testes host | Fixtures BMP/PBP/SFO, stubs PSP e compilação com GCC. Separar dados de teste dos arquivos reais do usuário; registrar casos e falhas injetadas. |

O contrato exato de `ScreenshotName` precisa ser definido sem aceitar conversões arbitrárias: preservar `%s`, `%04d` e `.bmp` na ordem documentada, admitindo prefixo e sufixo literais seguros; rejeitar outras conversões e caminhos que não caibam. Confirmar regras adicionais de compatibilidade antes da implementação caso existam configurações reais fora desse formato. O limite de buffer deve ser verificado após expansão, inclusive terminador.

## Erros e concorrência

- Falha de captura é propagada até o laço; não apagar arquivos pré-existentes se a criação falhar ou houver colisão. Falha de remoção também deve ser observável no resultado/log; não prometer remoção quando o sistema de arquivos a recusar.
- Escrita parcial positiva deve ser continuada; zero ou erro é falha. O tamanho declarado deve corresponder aos bytes efetivamente gravados.
- O buffer global de PBP é compartilhado entre leitura e thread de criação. O trabalho deve estabelecer propriedade exclusiva ou sincronização compatível com PSP; zerar ponteiros isoladamente não resolve concorrência. A compatibilidade das primitivas escolhidas deve ser verificada no PSPSDK.
- Os arquivos PBP/SFO válidos existentes e a identidade de homebrew devem permanecer compatíveis; fixtures incluem casos reais autorizados ou sintéticos equivalentes.

## Risks & Concerns

| Risco | Evidência | Mitigação |
| --- | --- | --- |
| Falso sucesso e vazamento em erro | `main.c:90`, `bitmap.c:188` | Falhas injetadas, asserção de retorno e contabilidade de recursos. |
| Stride fixo | `bitmap.c:71` | Fixtures 480 e 512 para todos os formatos. |
| Formato e truncamento de caminho | `main.c:112`, `main.c:283` | Parser restrito, buffers com tamanho e testes de limite. |
| Offsets e leituras não confiáveis | `sfo.c:29`, `pbp.c:48` | Fixtures malformadas, limites com aritmética segura e sanitizers onde disponíveis. |
| Buffer global compartilhado | `pbp.c:34`, `pbp.c:235` | Isolar propriedade ou sincronizar; teste de tentativas e interleaving controlado. |
| Sem testes nem hardware garantido | `AGENTS.md` | Testes host e build obrigatórios; registrar execução ou bloqueio de hardware sem declarar validação em PSP. |

## Verificação

O build existente usa `make` no PSPSDK e CI em `pspdev/pspdev:latest`. O comando host será introduzido na primeira tarefa e deverá executar código de produção. Executar o roteiro em VSH, jogo e homebrew quando houver PSP; registrar modelo, firmware, resultado e evidência. Nenhuma simulação comprova compatibilidade física.
