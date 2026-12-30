---
id: "APR-001"
title: "Inspecionar a propagação de falhas e a liberação de recursos na captura"
date: "2026-12-30"
status: "vigente"
evidence: "verificado"
source_refs:
  - repo: "prxshot"
    path: "main.c"
  - repo: "prxshot"
    path: "bitmap.c"
---

# Inspecionar a propagação de falhas e a liberação de recursos na captura

Na revisão estática, `take_shot` libera a memória somente após obter um framebuffer válido e ignora o retorno de `bitmapWrite`. Em `bitmapWrite`, o retorno de `fixed_write` também é ignorado. Ao testar esses caminhos, verificar separadamente o resultado propagado e a liberação da memória; a inspeção não demonstra a ocorrência de falhas em dispositivo.
