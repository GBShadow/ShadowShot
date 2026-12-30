# Evidências de execução

- Testes locais: `mingw32-make -f tests/Makefile test`, aprovados em 2026-12-30. Exercitam BMP, captura, nome, cabeçalho PBP, SFO, criação de PSCM e fluxo de captura. O SFO incluído no repositório foi lido além das fixtures sintéticas.
- Build PSP: `docker run --rm --mount "type=bind,source=<raiz>,target=/work" -w /work pspdev/pspdev:latest make`, aprovado; `prxshot.prx` gerado.
- Sanitizers: bloqueados no GCC MinGW instalado, que não encontra `libasan` nem `libubsan`; a imagem PSP usada no CI não fornece GCC host. O alvo `sanitize` existente cobre apenas o teste BMP, não a suíte completa.
- PSP físico: bloqueado por ausência de dispositivo conectado nesta sessão. O roteiro está em `docs/roteiro-validacao-psp.md`.
- Identificação de homebrew: comparação de diretório histórico pendente de fixture representativa ou dispositivo físico.

Esta evidência não substitui o relatório de verificação independente por requisito.
