# MG-1961 evidence (slot 6, 2026-12-22)

- Build: `mg_core_tests midigenesis` Release (agent-ninja-release, -j 5, build token), first compile clean.
- Own test: `ctest -R "^ai\.refused_plan_fix_staged$"` passed (`refused_plan_fix_check: OK`).
- Area run: `refused_plan|llm_plan|fixit|song_plan|planner` 12 of 12 passed.
- Planted fault caught: a stager that applies the fix to the song without the person (silent adopt) fails the song-head check.
- Refusals stored 0 events: unknown attempt, proposed attempt, no offered fix (orch.llmplan.no_fix), read-only workspace.
- Governance: interface index 0 defects; test honesty OK (2517 tests).
- No provider call (scripted mock), no spend, no golden change.
- Convergence T011: the orch.llmplan.repair_text refusal is now tested (a bare 65536-byte refused reply; its 1-byte fix exceeds 64 KiB; 0 events stored). refused_plan_fix_check: OK.
