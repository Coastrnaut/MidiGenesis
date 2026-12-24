# Outside converge: MG-4303 (private marks, stage 1)

- Date: 2026-12-24
- Commit: fc642405e1 (gate 2, MG-1807 run 20261224T082002Z)
- Batch: batch-04 (outside converge, decision 446 A3, 5b)
- Outcome: converged (stage 1; the leave-out items are stage 2, MG-4343..4345, and are met here by refusing every marked song, as FR-020 allows)
- Gaps: 0

All 49 `private.*` tests plus `policy.private_no_song` are registered with labels `private,tier_gate` and Passed in gate 2
(C:/GIT/MidiGenesis-tmp/spec6-logs/gate2/conv/gate2-results-02.tsv). Entry points: studio window panels (src/gui/private_marks_panel.cpp),
`studio private list|add|remove` (src/cli/studio/studio_private.cpp:193-210), every send route through the provider chain
(src/qt/provider_factory.cpp:398 and :464 push `PrivateGateProvider`, src/ai/provider/provider.cpp:262 -> src/ai/consent/private_gate.cpp:47),
CLI sends through `refusedAsPrivate` (src/cli/studio/studio_provider.cpp:362, called from studio_song.cpp:445, studio_auto.cpp:307/:927, studio_provider.cpp:484),
and both MCP servers (src/mcp/protocol/server.cpp:299).

| Item | Caller from entry point | Gate test (all `private,tier_gate`, Passed) | User-facing text (checked?) | Gap |
|---|---|---|---|---|
| FR-001, SC-007 (stage 1 half) | window: private_marks_panel.cpp:157 -> src/core/private_marks.cpp:261; CLI: studio_private.cpp:93 | private.window.marks; private.cli.person | mark list in plain words (checked) | none |
| FR-002 | track_manager_panel.cpp:169, section_edit_panel.cpp:182, pianoroll_accessible.cpp:79, pianoroll_raster.cpp:648 | private.window.marks | sign + accessible text (checked) | none |
| FR-003 | src/workspace/service.cpp:383; panel :182; studio_private.cpp:142 (`--confirm-visible-to-ai`) | private.marks.actors; private.window.marks; private.cli.person; private.cli.assistant | remove question names what AI sees (checked) | none |
| FR-004, FR-030 | src/workspace/private_present.cpp:146, :171 | private.window.sent_before; private.cli.person | one-sentence "what a mark does", recorded sends (checked) | none |
| FR-005..FR-009, FR-026, FR-028, FR-029 (count), SC-008 | stage 1: every route refuses a marked song (private_gate.cpp:47) | private.route.* (24 route tests) | fixed refusal text (checked) | none in stage 1 (leave-out = MG-4343..4345) |
| FR-010, FR-011, SC-003 | private_marks.cpp:162; src/core/private_marks_follow.cpp:244; src/gui/document.cpp:500, :535 | private.marks.life | n/a | none |
| FR-012, FR-013 | private_present.cpp:85, :135; src/workspace/selective_merge.cpp:935 | private.marks.history; private.marks.life | merge report names marks (checked) | none |
| FR-014 | private_marks_follow.cpp:202; src/gui/mainwindow.cpp:2391 | private.marks.edits; private.marks.other_song; private.window.copied | "copied part marked" notice (checked) | none |
| FR-015 | private_marks_follow.cpp:149; src/mgl/compiler.cpp:1492 | private.marks.rebuild | n/a | none |
| FR-016 | private_marks.cpp:367; src/mcp/workspace.cpp:158 | private.export.text; private.export.cli; private.export.window; private.export.import; private.export.rescued; private.route.r12_files | "from a song with private parts" line, no-protection notice (checked) | none |
| FR-017, SC-005 | private_marks.cpp:136; private_present.cpp:205 | private.marks.damage | which song and why (checked) | none |
| FR-018, SC-004 | private_marks.cpp:204 (version 1 for unmarked songs) | private.marks.old; existing hash/request-text tests in the product suite (Passed) | n/a | none |
| FR-019 | src/core/score.cpp:95 (version 2 only with marks) | private.marks.old | n/a | none |
| FR-020, FR-021, FR-035, SC-001, SC-002, SC-006 | provider_factory.cpp:398/:464 -> provider.cpp:262 -> private_gate.cpp:47 (no statement = refused) | private.route.*; private.route.unknown; private.gate.rule; policy.private_no_song | stable codes e.g. `private.no_statement` (checked) | none (planted-fault red logs not in the gate: T019-type tasks still open) |
| FR-022, FR-024 | provider_factory.cpp:376, :439 | private.gate.saved; private.gate.retry; private.gate.running; private.gate.other_song | "a request on its way can't be called back" (checked) | none |
| FR-023 | provider.cpp:285; src/ai/provider/structured.cpp:497 | private.gate.no_fallback | n/a | none |
| FR-025 | window: src/gui/private_line.cpp; CLI: studio_provider.cpp:370-378 prints `private_parts:` via private_gate.cpp:42 (also "No part of this song is marked private.") | private.window.line; private.route.r8_critique; private.route.r9_plan_file | line checked never in the sent text (private_routes_cli_check.cpp:91-142) | none (T079 of the earlier converge is met in the code) |
| FR-027 | service.cpp:387 | private.answer | n/a | none |
| FR-031..FR-033 | server.cpp:299 | private.route.r12_song; private.route.r12_song_states; private.route.r12_files | fixed sentence (checked) | none |
| FR-034, FR-036, SC-011 | docs/guides/privacy-security.md, docs/mcp/README.md, server.cpp:61, src/ai/consent/privacy_summary.cpp:72 | private.docs | page and consent texts (checked) | none |
| FR-037 | marks and gate shipped together | (order of merge; gate 2 contains both) | n/a | none |
| SC-009 | private_present.cpp:85 | private.speed (reports a number, no threshold) | n/a | none (number reported only) |

Notes: tasks.md boxes are all open (none ticked by this reader). Stage-2 work stays with MG-4343..4345. Limits that stay and are
on the public pages: a request already on its way can't be called back; an assistant with its own file access can read the file.
No Convergence phase appended.
