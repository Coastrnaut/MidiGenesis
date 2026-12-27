# Outside converge: MG-2376 (theme return on another instrument, open prechorus device, form review label)

Date 2026-12-24. Commit fc642405e1. Batch batch-04 (outside converge, decision 446 A3, 5b).
Outcome: gaps. Gaps: 2. Convergence tasks T015-T016 appended to tasks.md (Phase 7). This replaces nothing: the group's own
"Converge table (2026-12-22)" in tasks.md stays as written.

Entry points. Theme return: CLI `midigenesis adherence` src/cli/main.cpp:3761 -> src/cli/adherence_cli.cpp:58 runAdherenceCommand -> :92
briefAdherenceJson (src/analysis/adherence/brief_parse.cpp:397, :416) -> src/analysis/adherence/structure_adherence.cpp:91-95 (refusal), item
section.theme_return (theme_return.cpp). Also `studio adherence` -> adherence_instrument.cpp:369, :463.
Form review label: CLI `studio analyze form-review` src/cli/studio/studio_analyze_form_review.cpp:41 cmdFormReview -> :56 formReviewToJson
(src/orchestration/specialists/form_specialist.cpp:559); MCP src/mcp/tools/inspection_tools.cpp:273.
Open device: proposeForm's open branch (form_specialist.cpp:647-725) has no product caller. The only product caller of proposeForm,
src/orchestration/specialists/specialist_stage.cpp:130-140, always asks for device "development"; no CLI command or MCP tool builds a FormRequest.
Gate tests (tier_gate, all Passed): `backlog.r8_103.ac01`, `backlog.r8_103.ac02`, `backlog.r8_103.ac03` (mg2376_form_extensions_check, library
level), `test_orch_form`, `cli.r6_studio_adherence`, `core.metric_baseline`.

| Item | Caller from entry point | Gate test | User-facing text | Gap |
|---|---|---|---|---|
| FR-001 | brief_parse.cpp (theme_return field) via `midigenesis adherence` | backlog.r8_103.ac01 (Passed), library | - | CLI path not tested in the gate |
| FR-002 | structure_adherence.cpp item via the CLI chain | backlog.r8_103.ac01 (Passed), library | item requested/actual strings (checked at library level) | (same) |
| FR-003 | structure_adherence.cpp:179 | backlog.r8_103.ac01 (Passed), library | carrier, source, similarity, exact | (same) |
| FR-004 | structure_adherence.cpp:94-95 -> CLI exit 5 | backlog.r8_103.ac01 (code checked, not exit 5) (Passed) | "section <n> theme_return '<x>' must name an earlier section" (not checked) | exit 5 not tested |
| FR-005 | form_specialist.cpp:228, :234, :647; not reached | backlog.r8_103.ac02 (Passed), library | - | not reached |
| FR-006 | form_specialist.cpp:673-700; not reached | backlog.r8_103.ac02 (Passed) | - | not reached |
| FR-007 | form_specialist.cpp:700-725; not reached | backlog.r8_103.ac02 (song.mid dominant) (Passed) | - | not reached |
| FR-008 | form_specialist.cpp:649-672; not reached | backlog.r8_103.ac02 (refusals) (Passed) | codes orch.form.locked / orch.form.bad_request | not reached |
| FR-009 | form review CLI and MCP above -> form_specialist.cpp:559 | backlog.r8_103.ac03 (exact text) (Passed), same function the CLI and MCP embed | "registry estimates (MG-273 metrics), not quality or listening" (checked) | none |
| FR-010 | unchanged devices | test_orch_form; backlog.r8_103.ac01 parity (Passed) | - | none |
| FR-011 | no registry change | core.metric_baseline; backlog.r8_103.ac03 (Passed) | - | none |
| FR-012 | offline, scripted mock | all above (Passed) | - | none |
| SC-001 | as FR-002 | backlog.r8_103.ac01 (Passed) | - | (FR-001 gap) |
| SC-002 | as FR-007 | backlog.r8_103.ac02 (Passed) | - | (FR-005 gap) |
| SC-003 | as FR-009 | backlog.r8_103.ac03 (Passed) | - | none |
| SC-004 | MG-214 tests, adherence goldens | test_orch_form; cli.r6_studio_adherence (Passed) | - | none |
| SC-005 | 200 bars x 16 tracks under 1 s | backlog.r8_103.ac01 (Passed) | - | none |

Gaps:
1. The `open` device (FR-005..FR-008, SC-002) is not reached from any CLI command, MCP tool or studio window action: the specialist stage
   always asks for "development". Task T015.
2. `theme_return` (FR-001..FR-004) is proved only at library level; no gate test runs it through `midigenesis adherence` or checks exit 5.
   Task T016.
