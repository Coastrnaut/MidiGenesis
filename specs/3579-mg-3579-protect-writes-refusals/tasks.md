# Tasks: Refusal tests for protected writes (MG-3579)

**Input**: spec.md, plan.md, contracts/refusal-suite.md
**Tests**: this feature is a test suite; written and compiled, not run (BUILD-1000; run at the pinned gate).

## Phase 1: Setup

- [X] T001 Create tests/core_standalone/protect_writes_refusal_check.cpp with the CHECK and CODE helpers (case name printed on failure) and the two-track song fixture
- [X] T002 Register program protect_writes_refusal_core_check (links mg_mcp) and test core.protect_writes_refusals (pass text "protect_writes_refusal_check: OK") in tests/generators/CMakeLists.txt

## Phase 2: User Story 1 - every refusal named (P1)

**Independent test**: `ctest -R "core\.protect_writes_refusals"` at the pinned gate.

- [X] T003 [US1] Case direct_writes: checkScopedResult refuses a note change outside the scope (regen.outside_scope, song unchanged); checkWriteClasses names a planted generate tool registered as a project write, in tests/core_standalone/protect_writes_refusal_check.cpp
- [X] T004 [US1] Case stale_variants: adoptVariant kept in a CandidateStore, then a hand edit; approve on the edited song is candidate.stale; adoptVariant on another song is variant.other_song, in the same file
- [X] T005 [US1] Case altered_hashes: adopt with a changed result and with a forged record; both approvals candidate.altered, in the same file
- [X] T006 [US1] Case shared_motifs: cloneThemeForCell then replace_motif on the clone; every other consumer's notes equal, in the same file
- [X] T007 [US1] Case crossing_notes: proposeSelectionRegeneration keeps a note that starts before the selection and sounds into it, in the same file
- [X] T008 [US1] Case cc_bend_leaks: a CC on another track and a bend on the scope track are each regen.outside_scope, in the same file
- [X] T009 [US1] Case disconnect: a kept candidate left unapproved leaves the song unchanged; a store rebuilt from the record refuses it on a changed song (candidate.stale), in the same file
- [X] T010 [US1] Case autonomous_resume: a second approve is candidate.applied, also after undo; approve after the song moved is candidate.stale, in the same file

## Phase 3: Polish

- [X] T011 Compile protect_writes_refusal_core_check through the build token (--target, -j 8, below normal); record "written, not run" (compiled 00:27 EST, build/s6-p-b6.log rc 0, token wait 0 min; written, not run; run deferred to the final test run)

## Dependencies

T001 -> T002 -> T003..T010 (one file, sequential) -> T011.

## Implementation strategy

One commit for the code after the spec commit (rule 9); the run waits for the pinned gate.

## Phase 4: Run-time dispatch refusal and registration (lead 2026-12-14)

- [X] T012 [US1] Add ToolContext::aiRole in include/midigenesis/mcp/tool_registry.h; refuse mcp.tool.generate_writes_song and mcp.tool.host_control_closed in ToolRegistry::call in src/mcp/tool_registry.cpp; set aiRole in both role tool loops in src/mcp/tools/role_tools.cpp
- [X] T013 [US1] Case runtime_dispatch in tests/core_standalone/protect_writes_refusal_check.cpp (handler not run on refusal; the person's host-control call runs)
- [X] T014 Add TIMEOUT 300 to the five new tests in tests/generators/CMakeLists.txt and their audit rows AUDIT-03011..03015 in tests/test-audit.tsv
- [X] T015 Compile mg_mcp and protect_writes_refusal_core_check through the build token; record "written, not run" (compiled 00:33 EST, build/s6-p-b8.log rc 0, token wait 0 min; written, not run; run deferred to the final test run)
