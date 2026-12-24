# Outside converge: MG-1979

- date 2026-12-24
- commit fc642405e1
- batch batch-00
- outcome converged (0 gaps)

Note: every box in tasks.md is `[ ]`, but T001-T010 are present in the code at fc642405e1 (fixtures
tests/fixtures/mgl/mg1979/ with 9 plans, check tests/core_standalone/mgl_crlf_compile_equal_check.cpp, registration
tests/mgl/CMakeLists.txt:971-977, fixits.cpp lineStart/lineEnd/lineEnding). The registration reads the version corpus
from tests/r6/mgl/versions/docs, not versions-v3 as T002 says.

| Item | (a) caller from entry point (file:line chain) | (b) gate test (name; labels; result) | (c) promise texts; checked? | Gap |
|---|---|---|---|---|
| FR-001 same song for 4 line endings | `midigenesis mgl compile` mgl_cli.cpp:1486 -> cmdCompile :639 -> mgl::compile :694 (lexer.cpp:74-75, 117-118 line rules) | mgl.crlf_compile_equal; tier_gate; Passed (song case, hash + SMF bytes :101-102, >=12 plans :172) | - | no |
| FR-002 same line/column, CR not a column | `midigenesis mgl validate` mgl_cli.cpp:1484 -> cmdValidate :386 -> mgl::checkPlan :395 -> editor.cpp:409 attachFixes -> fixits.cpp:651 computeFix -> lineStart :48 / lineEnd :60 | mgl.crlf_compile_equal; tier_gate; Passed (diagnostics case, >=8 plans :222) | diagnostic messages compared across forms | no |
| FR-003 fix helpers count breaks like the lexer | `midigenesis mgl validate` mgl_cli.cpp:1484 -> cmdValidate :386 -> mgl::checkPlan :395 -> editor.cpp:409 attachFixes -> fixits.cpp:651 computeFix -> lineStart :48 / lineEnd :60 | mgl.crlf_compile_equal; tier_gate; Passed (fixes case :234-235); mgl.fix_preview, mgl.fix_safety; tier_gate; Passed | - | no |
| FR-004 inserted line uses the file's ending | `midigenesis mgl validate` mgl_cli.cpp:1484 -> cmdValidate :386 -> mgl::checkPlan :395 -> editor.cpp:409 attachFixes -> fixits.cpp:651 computeFix -> lineStart :48 / lineEnd :60 -> fixUnclosed fixits.cpp:311,320, fixMissingHeader :358, lineEnding :72 | mgl.crlf_compile_equal; tier_gate; Passed (fix_line_ending goldens :250-256) | fix titles "close the block opened at line N before KW", "add the 'MGL 1' header line at the start"; checked via goldens | no |
| FR-005 LF unchanged | `midigenesis mgl compile` mgl_cli.cpp:1486 -> cmdCompile :639 -> mgl::compile :694 (lexer.cpp:74-75, 117-118 line rules) / `midigenesis mgl validate` mgl_cli.cpp:1484 -> cmdValidate :386 -> mgl::checkPlan :395 -> editor.cpp:409 attachFixes -> fixits.cpp:651 computeFix -> lineStart :48 / lineEnd :60 | mgl.crlf_compile_equal; tier_gate; Passed (LF goldens); mgl.fix_old_errors_unchanged, mgl.fix_corpus_unharmed, cli.r6_mgl_validate_fix_json, core.r6_mgl_version_corpus; tier_gate; Passed | - | no |
| FR-007 AI-reply plan compiles the same, reply kept | studio AI song flow gui/ai_song_flow.cpp:359 -> orch::checkLlmPlanReply llm_song_plan.cpp:688 -> extractMgl :698 | mgl.crlf_compile_equal; tier_gate; Passed (ai_reply case :199) | - | no |
| FR-006 no grammar change, no new code | n/a (constraint); no new code in diagnostic_registry | registry tests; version corpus Passed | - | no |
| SC-001 >=12 plans, equal songs and MIDI | as FR-001 | mgl.crlf_compile_equal; tier_gate; Passed | - | no |
| SC-002 >=8 planted plans, equal diagnostics | as FR-002 | mgl.crlf_compile_equal; tier_gate; Passed | - | no |
| SC-003 LF outputs unchanged | as FR-005 | as FR-005 | - | no |

## Gaps

None. Notes: tasks.md boxes are unticked; planted faults F1-F3 are not recorded in research.md (process only).
