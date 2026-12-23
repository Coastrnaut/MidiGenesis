# Converge: MG-4303 private marks

Read at 61dfbbc215, stage 1. **Nothing is built and no test has run**: the files pass the compiler's syntax check, one by one. So no row says "passed";
a row says where the code and the test that will show it are, or names the gap. The patches of the planted faults are
`C:/GIT/MidiGenesis-tmp/spec-handover/planted-4303-*.patch` (MG-4303, contracts/route-tests.md).

| Item | Code | Test | State |
|---|---|---|---|
| FR-001, SC-007 | src/core/private_marks.cpp:261, src/gui/private_marks_panel.cpp:157, src/cli/studio/studio_private.cpp:93 | `private.window.marks`, `private.cli.person` | in the code; not run. SC-007 "names what is left out": stage 2 |
| FR-002, AC-1 | src/gui/track_manager_panel.cpp:169, src/gui/section_edit_panel.cpp:182, src/gui/pianoroll_accessible.cpp:79, src/gui/pianoroll_raster.cpp:648 | `private.window.marks` | in the code; not run |
| FR-003, AC-3 | src/workspace/service.cpp:383, src/gui/private_marks_panel.cpp:182, src/cli/studio/studio_private.cpp:142 | `private.marks.actors`, `private.window.marks`, `private.cli.person`, `private.cli.assistant` | in the code; not run |
| FR-004, FR-030, AC-15 | src/workspace/private_present.cpp:171, src/workspace/private_present.cpp:146 | `private.window.sent_before`, `private.cli.person` | in the code; not run |
| FR-005 to FR-009, SC-008, AC-2, AC-4, AC-10 | every route refuses a song with any mark | every `private.route.*` | met by refusing; the cleaned copy is stage 2 |
| FR-010, AC-7, SC-003 | src/core/private_marks.cpp:162, src/gui/document.cpp:535 | `private.marks.life` | in the code; not run |
| FR-011 | src/core/private_marks_follow.cpp:244, src/gui/document.cpp:500 | `private.marks.life` | in the code; not run |
| FR-012, FR-013, AC-8 | src/workspace/private_present.cpp:85, src/workspace/private_present.cpp:135, src/workspace/selective_merge.cpp:935 | `private.marks.history`, `private.marks.life` | in the code; not run |
| FR-014, AC-18 | src/core/private_marks_follow.cpp:202, src/gui/mainwindow.cpp:2391 | `private.marks.edits`, `private.marks.other_song`, `private.window.copied` | in the code; not run. The command line and MCP don't say it; `studio private list` shows it |
| FR-015, AC-19 | src/core/private_marks_follow.cpp:149, src/mgl/compiler.cpp:1492 | `private.marks.rebuild` | in the code; not run |
| FR-016, AC-20 | src/core/private_marks.cpp:367, src/mcp/workspace.cpp:158 | `private.export.text`, `private.export.cli`, `private.export.window`, `private.route.r12_files` | in the code; not run |
| FR-017, AC-9, SC-005 | src/core/private_marks.cpp:136, src/workspace/private_present.cpp:205 | `private.marks.damage` (at least 24 forms); the unreadable song in the route tests | in the code; not run. The routes are tried with one unreadable form, not with each of the 24: all give the same state |
| FR-018, AC-16, SC-004 | src/core/private_marks.cpp:204 | `private.marks.old`; the unmarked song in the route tests; the stored hashes and request texts of the existing tests | in the code; not run |
| FR-019, AC-17 | src/core/score.cpp:95 | `private.marks.old` | in the code; not run. An old program itself wasn't started |
| FR-020, FR-021, FR-035, AC-5, AC-11, AC-12, SC-001, SC-002 | src/ai/consent/private_gate.cpp:47, src/ai/provider/provider.cpp:245; the routes: MG-4338, MG-4339 | every `private.route.*` | in the code; not run |
| FR-022, FR-024, AC-13, AC-14 | src/qt/provider_factory.cpp:376, src/qt/provider_factory.cpp:439 | `private.gate.saved`, `private.gate.retry`, `private.gate.running` | in the code; not run. "Write it again": the person starts the feature again; there is no button for it |
| FR-023 | src/ai/provider/provider.cpp:285, src/ai/provider/structured.cpp:497 | `private.gate.no_fallback` | in the code; not run |
| FR-025, AC-4 | src/gui/private_line.cpp, src/ai/consent/private_gate.cpp:42 | `private.window.line` | in the code; not run. **Gap G1** |
| FR-026, AC-21 | a marked song sends no words of the person either | every `private.route.*` | stage 2 |
| FR-027, AC-6 | src/workspace/service.cpp:387 | `private.answer` | in the code; not run |
| FR-028, AC-22 | no later request of a marked song goes out | `private.route.r8_critique`, `private.route.r7_roles_text` | met by refusing; matching the marks is stage 2 |
| FR-029 | the refusal with its code is recorded; the number of parts left out is stage 2 | `private.route.r12_song` | stage 2 |
| FR-031 to FR-033 | src/mcp/protocol/server.cpp:299 | `private.route.r12_song`, `private.route.r12_song_states`, `private.route.r12_files` | met by refusing everything |
| FR-034, FR-036 | docs/guides/privacy-security.md, docs/mcp/README.md, src/mcp/protocol/server.cpp:61, src/ai/consent/privacy_summary.cpp:72 | `private.docs` | in the code; not run |
| FR-037 | the marks and the gate are one branch | one gate for MG-4303 and MG-4338 to MG-4342 | by the order of the merge |
| SC-006 | src/ai/consent/private_gate.cpp:47 | `private.route.unknown`, `private.gate.rule` | in the code; not run |
| SC-009 | src/workspace/private_present.cpp:85 | `private.speed` | in the code; not run; no time measured yet |

## Gaps

- **G1, FR-025**: for a song without marks the command line prints no line before a send, because its output stays as it was. `studio private list` gives it. The request of a song with marks ends with the refusal.
- FR-005 to FR-009, FR-026, FR-028 (matching), FR-029, SC-008 and the second half of SC-007 belong to stage 2 (MG-4343 to MG-4345 and the tasks T058 on). In stage 1 their promise holds because nothing is sent.
- SC-009 and every other number is open until the build.
- Two limits that stay: a request that has started can't be called back (Claude Code may continue by itself inside it), and an assistant with its own access to the files can read them. Both are in the public pages.
