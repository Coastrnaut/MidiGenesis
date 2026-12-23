# Specification Analysis Report: MG-4053

Artifacts: spec.md, plan.md, tasks.md (with research.md, data-model.md, contracts/apply-rule.md, quickstart.md), constitution
3.1.0. Read-only analysis, 2026-12-22, slot 7 at 7e92b19c65.

## Findings

| ID | Category | Severity | Location(s) | Summary | Recommendation |
|----|----------|----------|-------------|---------|----------------|
| A1 | Ambiguity | MEDIUM | tasks.md T008 | "Redo (where the document offers it)" hedges FR-005, but StudioDocument has redo() (src/gui/document.h:83). | Make Redo a firm step of T008 through StudioDocument::redo. |
| C1 | Coverage | MEDIUM | spec SC-003; tasks T010 | Three of the four ways (kept candidate, re-imported candidate, MIDI re-import) reach the rule only through applyManualEdit; T010 calls applyManualEdit and change.commit, not the re-import entry points themselves. | Accept: the plan names the shared function as the single change; state in T010 and converge that the three ways share applyManualEdit (candidate_flow.cpp:407, reimport_candidate.cpp:178, midi_reimport.cpp:89). Add a MIDI re-import case only if cheap. |
| C2 | Coverage | LOW | spec US1 AC2; tasks T003 | "another edit" is covered by a second applied candidate, not a studio hand edit; the hand-edit path (envelopeWithScore) is the reference rule already. | Add one hand edit (doc.setComposition on a changed score) in T003 after the apply. |
| C3 | Coverage | LOW | spec FR-006 | "replay and reproduce of old songs give the same notes": T010 decodes the old stored version and compares the score; no replay command runs. | Accept: decoding is what replay reads; name it in converge. |
| U1 | Underspecification | LOW | tasks T012 | Existing tests that may encode the mirror after an edit are named but not yet read. | Read them during implement before the build (no build needed). |
| I1 | Consistency | LOW | plan Project Structure | The plan lists "tests/qt/CMakeLists.txt, tests/ai_actions.cmake or the workspace test list"; tasks fix tests/qt/CMakeLists.txt and tests/workspace/CMakeLists.txt. | Tasks are authoritative; no change needed. |

No duplication, no unresolved placeholder, no constitution conflict (mg_core stays Qt-free: both changed files are in the
Qt-free workspace layer; envelopeWithScore is in src/workspace/document_bridge.cpp in the same library).

## Coverage Summary

| Requirement Key | Has Task? | Task IDs | Notes |
|-----------------|-----------|----------|-------|
| FR-001 (plan text removed on detach, every way) | Yes | T006, T007, T003, T010 | |
| FR-002 (one rule, same music stays attached) | Yes | T006, T007, T004, T010 | |
| FR-003 (workbench says detached with reason, no proposals) | Yes | T003 | |
| FR-004 (only explicit attach re-attaches) | Yes | T003 | loadPlanText again |
| FR-005 (undo whole version; redo detached) | Yes | T008 | see A1 |
| FR-006 (old versions unchanged, differences named) | Yes | T010, T012 | see C3 |
| FR-007 (locks and stale base refused) | Yes | T010 | |
| FR-008 (person's way, planted fault) | Yes | T002, T003, T013 | |
| SC-001 | Yes | T003 | |
| SC-002 | Yes | T008 | |
| SC-003 | Yes | T010 | see C1 |
| SC-004 | Yes | T010 | |
| US1/AC1 | Yes | T003 | |
| US1/AC2 | Yes | T003 | see C2 |
| US1/AC3 | Yes | T003 | |
| US2/AC1 | Yes | T008 | |
| US3/AC1 | Yes | T010 | change.commit with a score |
| US3/AC2 | Yes | T010 | old stored detached version with its mirror |

Unmapped tasks: none (T001, T013, T014 are setup and verification).

## Metrics

- Requirements: 8 FR, 4 SC, 6 acceptance scenarios (18 keys)
- Tasks: 14
- Coverage: 18 of 18 keys have at least one task (100%)
- Ambiguities: 1; duplications: 0; critical issues: 0

## Next Actions

No critical issue. Proceed to implement, applying A1 and C2 inside T008/T003 (task text wording is unchanged; the test does
the firmer step) and stating C1/C3 in converge.
