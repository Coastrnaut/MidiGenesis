# Outside converge: MG-2339 (MGL `CUE n SECONDS`: the song ends on the cue)

Date 2026-12-24. Commit fc642405e1. Batch batch-04 (outside converge, decision 446 A3, 5b).
Outcome: gaps. Gaps: 1 (`mgl inspect` cue output has no gate test at the CLI). Convergence task T013 appended to tasks.md (Phase 5).

Entry points. CLI `midigenesis mgl compile` src/cli/mgl_cli.cpp:1487 dispatch -> :639 cmdCompile -> :694 mgl::compile -> parser src/mgl/parser.cpp:370-376,
semantic src/mgl/semantic.cpp:142-146, timeline src/mgl/timeline.cpp:287-336 (fit and mgl.cue.unreachable). CLI `mgl inspect` :824 cmdInspect ->
:838 previewJson (:761, cue block :802-818) <- src/mgl/preview.cpp:93-94. `mgl format`/JSON: src/mgl/format.cpp:56, src/mgl/ast_json.cpp:419, :808.
Gate test: `backlog.r8_066.ac01` (mg2339_cue_check; tier_gate; Passed), library level. Version corpus row r11-example-cue
(tests/r6/mgl/versions-v3/manifest.json:566) through core.r6_mgl_version_corpus (Passed).

| Item | Caller from entry point | Gate test | User-facing text | Gap |
|---|---|---|---|---|
| FR-001 | parser.cpp:370-376; ast_json.cpp:419/808; format.cpp:56; semantic.cpp:142 | backlog.r8_066.ac01 (Passed) | mgl.sem.range message (not checked word for word) | none |
| FR-002 | mgl compile -> timeline.cpp:287-320 one added tempo at the last section's first bar | backlog.r8_066.ac01 (end within 1 ms from the exported SMF) (Passed) | - | none |
| FR-003 | timeline.cpp:324-336 | backlog.r8_066.ac01 (unreachable and before-start refused) (Passed) | "the cue needs <T> BPM from bar <b> (more than 15% ...)" with a bar-count hint (code and named tempo/bar checked) | none |
| FR-004 | mgl inspect -> mgl_cli.cpp:824 -> :802-818; preview.cpp:93 | backlog.r8_066.ac01 checks the PreviewReport only (Passed) | inspect JSON start_seconds, end_seconds, cue {seconds, end_seconds, tempo_bpm, bar}: not checked at the CLI | CLI output not tested in the gate |
| FR-005 | all paths guarded by `if (cueSeconds)` | backlog.r8_066.ac01 (no-CUE text, JSON, format, SMF, inspect equal to goldens); core.r6_mgl_version_corpus (Passed) | - | none |
| FR-006 | resources/mgl/diagnostics.json:582; docs/mgl/grammar/mgl-1.ebnf:78, mgl-1.grammar.json:294; schema.cpp:133; diagnostic_registry.cpp:112 | governance/docs checks of the gate (product guards); backlog.r8_066.ac01 (Passed) | grammar and schema documents | none |
| FR-007 | no metric or registry row touched | core.metric_baseline (Passed) | - | none |
| SC-001 | as FR-002 | backlog.r8_066.ac01 (Passed) | - | none |
| SC-002 | as FR-003 | backlog.r8_066.ac01 (Passed) | - | none |
| SC-003 | existing MGL tests | gate product suite (all Passed) | - | none |

Gaps:
1. FR-004: the `mgl inspect` JSON for a cue plan (mgl_cli.cpp:802-818) is not run by any gate test; the test reads the library report.
   Task T013 adds a gated CLI check.

Notes: every original task box in tasks.md is still open although the code and tests exist (record keeping for the lead).
