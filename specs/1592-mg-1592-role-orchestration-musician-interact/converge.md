# Outside converge: MG-1592 (paused work shown apart from failed composition)
Date: 2026-12-24. Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z). Batch: batch-02 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (2)
The paused outcome, the paused/failed split, the per-section counts and the song flow's last-step text are built, reached
from `midigenesis_ws compose`, MCP `song.compose_draft` and the studio's AI song flow, and both gate tests passed. Missing:
the CLI text after a time stop (the one product route to a paused song) drops the paused sentence and the paused and
section lines, no gate test checks the CLI or MCP text, and no test covers "never asked after a refusal counts as failed".

Entry points: CLI `midigenesis_ws compose` -> src/cli_ws/ws_cli.cpp:2800 -> `cmdCompose` (:2362; offline, `--time-limit` sets
`o.budget.maxWallMs` :2373) -> `orch::runFullSongWorkflow` (:2461). MCP `song.compose_draft` -> src/mcp/tools/song_workspace_tools.cpp:472/495
-> `composeDraft` (:268) -> `runFullSongWorkflow` (:312). Both -> src/orchestration/full_song_workflow.cpp:612 -> `recordMissingParts`
(:977, body :419-456). Studio: AI song flow window, src/gui/ai_song_flow.cpp:53 connects `ComposerSessionService::updated` ->
`composerUpdated` (:621) -> `generationEndText` (:642-658). (The product compose route is offline only, ws_cli.cpp:2365 and
song_workspace_tools.cpp:273, so a paused song comes from the time limit; the gate test reaches budget/cancel stops through
the same `runFullSongWorkflow` with a scripted mock.)

| Item | (a) Caller from a product entry point | (b) Gate test (labels, result) | (c) Promise texts, checked by | Gap |
|---|---|---|---|---|
| FR-001 | entry -> runFullSongWorkflow -> src/orchestration/song_outcome.cpp:98-102 `songOutcome` (Paused when every missing part is budget or cancelled, :68 `isPausedReason`) | backlog.cap_0216.ac01_separate_paused_work_failed_composit (tier_gate) Passed; tests/orchestration/song_outcome/paused_or_failed_check.cpp:39 (paused), :75 (mixed -> Incomplete), :96-97 (failed only), planted :50-53 | outcome name "paused" (song_outcome.cpp:109); checked :39, :48 | None |
| FR-002 | `pausedParts`/`failedParts` (song_outcome.cpp:70-81); JSON `paused` per part (:59); text `missing:` vs `paused:` lines (:168-169); CLI ws_cli.cpp:2511, MCP song_workspace_tools.cpp:337 | same test, Passed; :40, :45, :75-86 | "missing: ...", "paused: ..." lines; checked paused_or_failed_check.cpp:45, :82-86 | None |
| FR-003 | full_song_workflow.cpp:421-455 fills `SectionState` (header full_song_workflow.h:254-259); JSON `sections` song_outcome.cpp:197-211; text `sectionLines` :153-163; not-asked parts -> `missing::kNotAsked` (:89), not paused, so counted failed (full_song_workflow.cpp:453) | same test, Passed; `checkSections` :19-30 (bars, sum, draft), :64 "no draft yet" | "<label> (bars a-b): w of n ranges written, p paused, f failed ...; draft X / no draft yet" (song_outcome.cpp:156-161); checked :45 (`section: `), :64 | No test covers parts never asked for after a refusal counting as failed |
| FR-004 | `songOutcomeSentence` song_outcome.cpp:119-124; CLI prints it only when there is no time stop (ws_cli.cpp:2510) and after a time stop keeps only `missing:` lines (:2511-2512); MCP note always (song_workspace_tools.cpp:335-338) | same test, Passed; :42, :45 (paused, kept, higher limit, never "failed") on the report text only | "The song is paused: the budget is used up. N bar ranges are not written yet; what was written is kept. To finish it, compose again with a higher limit." (song_outcome.cpp:121-123); not checked in the CLI or MCP output by any gate test | CLI text after a time stop drops the paused sentence and the paused/section lines; CLI and MCP text untested |
| FR-005 | studio AI song flow -> ai_song_flow.cpp:621-640 (`sectionsWithChanges`, src/orchestration/section_changes.cpp:9) -> `generationEndText` :646-655 | backlog.cap_0216.ac01_song_flow_ending (tier_gate) Passed; tests/gui/status_text/test_status_text_outcome.cpp:34-40; `sectionsWithChanges` also paused_or_failed_check.cpp:100-120 (:116) | "generation is paused at its step limit", "generation is paused, it was cancelled", "generation failed", " Sections with changes waiting: ..." (ai_song_flow.cpp:648-655); checked test_status_text_outcome.cpp:34-40 | None |
| FR-006 | `generationEndText` and `songOutcome*` are read-only text builders; nothing calls a provider or resume from them | backlog.cap_0216.ac01_song_flow_ending Passed (pure text call, test_status_text_outcome.cpp:22-31); paused_or_failed_check.cpp:61 `run.sent->count() == 0` for the nothing-written case | test header text "nothing is sent or resumed" (test_status_text_outcome.cpp:1-2) | None |
| SC-001 | as FR-001/FR-003 | backlog.cap_0216.ac01_separate_paused_work_failed_composit Passed; paused_or_failed_check.cpp:40 (all unwritten paused, failed empty) | n/a | None |
| SC-002 | as FR-003 | same test, Passed; :24 `planned == written + paused + failed + empty` per section, :29 totals | n/a | None |
| SC-003 | as FR-002 | same test, Passed; :78-80 no common key between paused and failed | n/a | None |

## Gaps
- FR-003: no test that a part never asked for after a refusal (MG-1370) counts as failed in the section counts.
- FR-004: `midigenesis_ws compose` text after a time stop omits the paused sentence, "paused:" and "section:" lines (ws_cli.cpp:2510-2512); no gate test checks the CLI or MCP paused text.
