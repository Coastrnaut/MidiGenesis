# Analysis: MG-1634

| ID | Category | Severity | Location | Summary | Fix |
|---|---|---|---|---|---|
| C1 | Coverage | MEDIUM | spec Edge Cases (another branch's base) vs T002 | Only the song tool route checked it | T002 adds the "idea" token case on the assistant route |
| A1 | Ambiguity | LOW | tasks planted-no-base | "leave the token empty" might not bypass the check (an empty token may be refused elsewhere) | The fault now passes main's current token, which surely bypasses it |

Coverage: FR-001 T002 (assistant route) and cli.r6_ws_promote_merge (song tool route, evidence); FR-002 T002 (head and
count); FR-003 T002 (retry with the new base); FR-004 T003, T004. SC-001 and SC-002 T002 plus the cited test.
Metrics: 4 requirements, 2 success criteria, 6 tasks, coverage 100%, 0 critical, 0 high, 1 medium and 1 low (fixed).
Constitution: test only; Qt-free; offline; no model, provider or spend; no metric rows. Song kinds: workspace songs.
Already on main: the refusal itself, on both routes, through one path (MG-654/690 `runMergeAction` with the base token;
song tool test cli.r6_ws_promote_merge). New: the assistant-route stale check and the AC test name.
Ruling needed: the ledger names only "backlog.cap_0254.ac01" and no id owns CAP-0254 AC-1; this spec registers
`backlog.cap_0254.ac01_promote_refuses_stale_revision` under MG-1634.
