---
id: "APR-002"
title: "Comparar bytes históricos ao preservar identificadores"
date: "2026-12-30"
status: "vigente"
evidence: "verificado"
source_refs:
  - repo: "prxshot"
    path: "sfo.c"
  - repo: "prxshot"
    path: "tests/test_pbp_integration.c"
---

# Comparar bytes históricos ao preservar identificadores

Um identificador derivado de metadados pode depender de bytes além do valor textual. Ao limitar a leitura, teste os bytes efetivamente encaminhados ao cálculo, inclusive os posteriores ao registro. Leituras antigas de memória não inicializada não permitem reconstruir um identificador histórico de forma determinística.
