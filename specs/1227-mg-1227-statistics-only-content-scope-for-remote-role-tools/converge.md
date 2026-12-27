# Outside converge: MG-1227
Date: 2026-12-24. Commit: fc642405e1. Batch: batch-03 (outside reader, decision 446, dialogue A, A3; group-brief 5b).
Outcome: gaps (4)
Skill result: tasks_appended (Phase 7, T017..T019)

Entry chain used below ("RR"): `studio role run` — src/cli/main.cpp → studio registry src/cli/studio/studio_commands.cpp:231
(addRoleCommands) → row "role run" src/mcp/studio/studio_roles.cpp:515 → cmdRoleRun :232 → scope parse :270-278 →
mcp::buildRoleClientTools :286 → src/mcp/tools/role_tools.cpp:442 orch::entryUnderScope →
src/orchestration/roles/role_tools.cpp:163 → ai::runToolLoop studio_roles.cpp:354/357.
Gate results are gate 2 (product guards). Labels from ctest-fc64-names.tsv.

| Req | Entry point and caller chain (file:line) | Reached | Gate test (labels) | Gate result | User-visible promise | Promise tested by | Gap |
|-----|------|-----|-----|-----|-----|-----|-----|
| FR-001 | RR; values parsed at studio_roles.cpp:270-278 via role_tools.cpp:143 contentScopeFromName | yes | ai.content_scope (ai,tier_gate) scopeNames; core.r6_studio_role_run (tier_gate) | Passed; Passed | `--content-scope` help: "literal-notes (default) or statistics-only (...)" studio_roles.cpp:525 | governance.r6_studio_cli_reference (generated-staleness,governance,tier_fast,tier_gate), Passed (generated reference golden) | — |
| FR-002 | Workspace binding: RR → role_tools.cpp(mcp):442 skip + entryUnderScope drops include_score (orch role_tools.cpp:163-169). Session binding: role_tool_session.cpp:25 filters, but no product code sets RoleToolPolicy::contentScope (only tests, content_scope_check.cpp:173) | partial (workspace yes; session binding only from tests) | ai.content_scope (sessionBinding, workspaceBinding); core.r6_studio_role_run (tools_offered = literal − 3) | Passed; Passed | tools_offered count in result | core.r6_studio_role_run (roles_check.cpp:552) | session binding statistics-only not reached from a product entry point |
| FR-003 | RR → ai::runToolLoop studio_roles.cpp:354 → src/ai/provider/toolloop.cpp:191-195 `tool.unknown` before any handler; belt: song_tools.cpp:954 | yes | ai.content_scope (refusedNotesCall: tool.unknown, 0 handlers, no "pitch", 1 provider call); test_tool_loop (tier_gate) | Passed; Passed | "the model called a tool that was not offered (...); nothing was run" toolloop.cpp:194 | ai.content_scope checks the code, not the text | — |
| FR-004 | Statement added at src/ai/consent/privacy_summary.cpp:56 when PrivacySummaryInput::statisticsOnlyRoleTools; product summary built at src/gui/ai_settings_page.cpp:445 via src/qt/ai_account.cpp:97 privacyInputFor, which never sets the flag | no | ai.content_scope privacySummary; backlog.mg2356.ac01..03 (tier_gate) | Passed | "Role tools share statistics only: note events (song.notes), the plan text (song.plan), motifs (song.motifs) and the full score are not offered to the model." | ai.content_scope (golden, core level only) | sentence never shown by any product route (open T013) [privacy] |
| FR-005 | RR default scope LiteralNotes studio_roles.cpp:270; entryUnderScope returns entry unchanged role_tools.cpp:164 | yes | ai.content_scope (scopeNames, default lists, session default song_notes runs); core.role_tools (tier_gate); core.privacy_summary (tier_gate) | Passed | default summary text unchanged | ai.content_scope privacySummary ("statistics-only text = default + one line") | — |
| FR-006 | RR studio_roles.cpp:270-278 refuses `studio.usage.content_scope` before tools are built; result field :306, also on --dry-run (:330-341 returns `out`) | yes | core.r6_studio_role_run (roles_check.cpp:546-557: default, statistics-only dry run, bad value exit 2) | Passed | "--content-scope must be literal-notes or statistics-only; nothing was sent or staged" | core.r6_studio_role_run checks exit 2 only, not the text | — |
| FR-007 | Filter in builders: mcp role_tools.cpp:442 and role_tool_session.cpp:25 (not in UI) | yes (via RR) | ai.content_scope (both builders) | Passed | n/a | n/a | — |
| FR-008 | Core scope code in src/orchestration (mg_core); tests use RecordingProvider/mock only | yes | governance.qt_free_core, build.qt_free_core_guard, build.core_only (tier_fast,tier_gate) | Passed | n/a | n/a | — |
| FR-009 | RR result `tools_offered` studio_roles.cpp:305, `content_scope` :306 | yes | core.r6_studio_role_run (dry-run result; the non-dry run checks default only) | Passed | result JSON `content_scope`, schema :540 | core.r6_studio_role_run | — |
| FR-010 | Scope code is provider-independent, but the only product route (RR) accepts mock:/replay: providers only (studio_roles.cpp:240-247); no Claude/compatible/local route passes a scope | no (mock/replay only) | ai.content_scope (mock providers) | Passed | n/a | n/a | real provider kinds not reached with the scope [privacy] |
| FR-011 | RR → song tools under scope (song_tools.cpp:954, :984); song.read/history stripped mcp role_tools.cpp:531-541 | yes | ai.content_scope noNoteDataSent (all offered tools, both bindings, every role, planted data searched) | Passed | tool descriptions role_tools.cpp:540,542 | not checked by text | — |
| FR-012 | RR → song.check_draft / song.propose_change → song_tools.cpp:577 checkDraftWithoutNotes, :617, songWithoutNotes :872 | yes | ai.content_scope guessesRevealNothing (8 themes, 254 transpositions, literal controls) | Passed | answer "sentence saying what was not checked" | ai.content_scope (no plan path / note id hints) | — |
| FR-013 | RR → mcp role_tools.cpp:531-535 withoutNoteHints; descriptions :539-542 | yes | ai.content_scope versionTextsWithheld (reason and hash absent, literal control) | Passed | "This task shares statistics only: the typed reasons are left out." | not checked by text | — |
| FR-014 | RR studio_roles.cpp:322-323 appends statisticsOnlyGuidance (role_tool_session.cpp:99); session path role.cpp:470 | yes (RR) | ai.content_scope guidanceSaysWhatIsMissing | Passed | "This task shares statistics only ... describe the change you suggest in your answer." | ai.content_scope (substring checks) | — |
| SC-001 | as FR-002 (workspace via RR) | yes | ai.content_scope (recording mock tool lists) | Passed | — | — | — |
| SC-002 | as FR-003 | yes | ai.content_scope | Passed | — | — | — |
| SC-003 | as FR-004: golden exists, text not reachable in product | no | ai.content_scope privacySummary | Passed | content_scope sentence | ai.content_scope | statistics-only summary not produced by any product route [privacy] |
| SC-004 | default goldens | yes | core.role_tools, core.role_tool_use, core.privacy_summary (tier_gate) | Passed | — | — | — |
| SC-005 | as FR-012/FR-013 | yes | ai.content_scope guessesRevealNothing, noNoteDataSent | Passed | — | — | — |

## Gaps
1. FR-002: the session binding's statistics-only filter (src/orchestration/roles/role_tool_session.cpp:25) is reached only from tests; no product code sets RoleToolPolicy::contentScope (spec Assumptions admit "No product route sets it for a session today"). [privacy]
2. FR-010: the scope reaches only `studio role run`, which refuses every provider except mock: and replay: (src/mcp/studio/studio_roles.cpp:240-247); no route runs Claude, a compatible server or a local server with the scope. [privacy]
3. FR-004: `content_scope` statement (src/ai/consent/privacy_summary.cpp:56) is never shown: src/qt/ai_account.cpp:97 privacyInputFor never sets statisticsOnlyRoleTools; tasks.md T013 is open and says so. [privacy]
4. SC-003: same cause as FR-004; the golden passes at core level only. [privacy]
