# 🗺️ Estrutura de Código e Arquitetura — prxshot

> Este mapa orienta humanos e agentes de IA sobre a responsabilidade de cada arquivo e as fronteiras do projeto. Mantenha este arquivo sincronizado sempre que criar ou mover módulos.

---

## 🏗️ Visão Geral da Arquitetura

- **Modelo:** Plugin PRX em modo kernel para PSP (`-nostdlib`, `USE_KERNEL_LIBC = 1`, `USE_KERNEL_LIBS = 1`).
- **Linguagem & Toolchain:** C99 e assembly MIPS, compilados com PSPSDK (`psp-gcc`, `psp-fixup-imports`, `psp-prxgen`).
- **Ponto de Entrada:** `module_start` / `thread_start` em [main.c](../main.c).
- **Artefato Final:** `prxshot.prx` (gerado a partir de `prxshot.elf` via [Makefile](../Makefile)).

---

## 📂 Mapa de Diretórios e Arquivos

```text
ShadowShot/
├── main.c                  # Ciclo de vida do plugin, hooks de módulo, configuração, nomes, captura e thread PSCM
├── bitmap.c / bitmap.h     # Conversão de framebuffer (565, 5551, 4444, 8888) e escrita transacional BMP 24-bit
├── pbp.c / pbp.h           # Leitura/validação de PBP, geração/leitura de gameid e escrita transacional de PSCM.DAT
├── sfo.c / sfo.h           # Validação e leitura de PARAM.SFO / xmb.sfo (DISC_ID, TITLE e geração de SFO reduzido)
├── logger.c / logger.h     # Escrita em log (kwrite), fallback ms0:/ef0: (klog_error) e macro kprintf
├── kalloc.c / kalloc.h     # Alocação e liberação de blocos de memória do kernel PSP
├── minIni.c / minIni.h     # Parser INI somente leitura para prxshot.ini
├── minGlue.h               # Adaptação do minIni para APIs de arquivo do PSPSDK (sceIoOpen/sceIoRead/sceIoClose)
├── imports.S / exports.exp # Imports de stubs do sistema e tabela de exports do módulo PRX
├── pspdefs.h               # Definições complementares de estruturas do PSP
├── prxshot.ini             # Configuração padrão do plugin
├── xmb.sfo                 # Metadados base usados ao criar PSCM.DAT no VSH
├── default_icon0.png       # Ícone padrão quando não há ícone de origem
├── tests/                  # Suíte de testes host em C99 com stubs do PSP, ASan/UBSan e validadores Python
│   ├── include/            # Headers stub do PSPSDK para compilação host
│   ├── Makefile            # Alvos test, sanitize e clean
│   └── *.c / *.py          # Testes unitários, de integração e validadores auxiliares
├── scripts/                # Utilitários de governança (sync_docs.py)
├── .github/workflows/      # CI: testes host, sanitizers, validação de docs e build PSPSDK
└── docs/                   # Governança, postmortems, aprendizados e roteiro de validação em PSP
```

### Responsabilidades dos Módulos Principais

| Arquivo | Responsabilidade | Limites / Invariantes |
| :--- | :--- | :--- |
| `main.c` | Inicialização, leitura de `prxshot.ini`, monitoramento de botões, `take_shot`, criação de nome, controle da `pbp_thread` e retentativa de logs | Não criar segunda `pbp_thread` enquanto o status da atual não confirmar encerramento; liberar memória em todos os caminhos |
| `bitmap.c` | Rejeitar formato/stride inválidos, converter linhas usando a largura real do framebuffer e gravar BMP de forma exclusiva | Nunca sobrescrever ou remover arquivo preexistente; retornar `-2` se falhar ao remover BMP parcial |
| `pbp.c` | Validar cabeçalho/offsets PBP, calcular `gameid` (SHA-1 do título), ler `DISC_ID` e criar `PSCM.DAT` | Alocar buffer por chamada; fechar todos os descritores em `cleanup`; retornar `-2` se falhar ao remover `PSCM.DAT` parcial |
| `sfo.c` | Validar cabeçalho, índices, chaves, valores e capacidades antes de copiar ou montar SFO | Leitura limitada de até `sizeof(struct sfo)` bytes pós-SFO em `TITLE`, com restante zerado |
| `logger.c` | Append com loop de escrita curta, checagem de `sceIoClose` e fallback entre `ef0:/prxshot.log` e `ms0:/prxshot.log` | Rejeitar `!basedir || !buffer || buflen <= 0` em `klog_error` |
| `kalloc.c` | Wrapper de partição de memória do kernel PSP | Cada alocação deve ser liberada exatamente uma vez |
| `minIni.c` / `minGlue.h` | Leitura de opções de `prxshot.ini` | Somente leitura (`INI_READONLY`), sem ponto flutuante (`INI_NOFLOAT`) |

---

## 🔒 Invariantes do Repositório

1. O código-fonte do plugin permanece na raiz para compatibilidade direta com o `Makefile` e o PSPSDK.
2. Qualquer alteração em `pbp.c`, `sfo.c`, `bitmap.c`, `logger.c` ou `main.c` deve manter os testes host (`make -f tests/Makefile test`), sanitizers (`sanitize`) e build PSPSDK (`make`) passando sem símbolos indefinidos (`psp-nm -u prxshot.elf`).
3. Artefatos gerados (`*.o`, `exports.c`, `prxshot.elf`, `prxshot.prx`, `tests/build*`) não são versionados.
