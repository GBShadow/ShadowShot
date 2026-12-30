# LESSONS - auto-maintained by scripts/lessons.py

> Machine-owned. Do NOT hand-edit. Changes are overwritten on the next `lessons.py` write.
> Canonical state lives in `.specs/lessons.json`. Edit lessons only via the script.
> promote_threshold=2 distinct features · window_days=45 · quarantine_threshold=2

## Confirmed (load these at Specify/Design)

Corroborated across multiple features. Safe to apply as guidance.

_none_

## Candidates (under observation - do NOT load as guidance yet)

Seen once or not yet corroborated. Tracked, not trusted.

### L-001 - Teste diretamente a propagação de falhas nas funções que executam trabalho assíncrono.
- signal: `surviving_mutant` · recurrence: 1 feature(s) · scope: `main.c` · harmful: 0
- features: confiabilidade-plugin
- evidence: main.c:222 (main.c)
- last seen: 2026-12-30T23:05:50Z

### L-002 - Verifique o registro de falhas de remoção além do código de retorno de limpeza.
- signal: `ac_gap` · recurrence: 1 feature(s) · scope: `pbp.c` · harmful: 0
- features: confiabilidade-plugin
- evidence: SHOT-07 (pbp.c)
- last seen: 2026-12-30T23:05:50Z

### L-003 - Injete falha de remoção no produtor real e verifique o código propagado ao registrador.
- signal: `surviving_mutant` · recurrence: 1 feature(s) · scope: `pbp.c` · harmful: 0
- features: confiabilidade-plugin
- evidence: pbp.c:269 (pbp.c)
- last seen: 2026-12-30T23:11:46Z

## Quarantined (failed when applied - ignore)

A confirmed lesson that recurred alongside failure. Kept for the maintainer to review.

_none_
