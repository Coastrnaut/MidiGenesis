# Converge: MG-4158 (2026-12-22, slot 1, branch fix/mg-4158-4159-lost-edits)

Result: converged; no task appended. Tests: `backlog.mg4158.ac01..ac04`, `core.r6_revision_arms`, `backlog.r8_447.ac01`,
`.ac02` pass on the slot build (logs test65.log and test67.log in the slot-1 scratch folder); all four ac tests fail on the
build before the fix (start_revision missing, seed 1 song, lock refused, no refusal).

| Item | Met by (code) | Test |
|---|---|---|
| FR-001 start from main's song | src/orchestration/revision_arms.cpp:176 (`initial = start.score`); src/cli/studio/studio_auto.cpp:772 (snapshot of main) | ac01 (hand edit kept), core.r6_revision_arms (edited start) |
| FR-002 only the located part changes | revision_arms.cpp:75 takeTrack, :241, :251-252 `part_leak`; located repair span hash (existing, :246-249) | ac01 (`differing` on the other parts) |
| FR-003 distance measured on the start | revision_arms.cpp:177 | ac02 (initial_distance = the seed 2 song's) |
| FR-004 locked music refused `locked` | revision_arms.cpp:254-255 | ac03 (KEYS lock: no round accepted, refusal `locked`) |
| FR-005 refusals before any write | studio_auto.cpp:776 (no plan), :779 (other plan); revision_arms.cpp:180, :182 (`start_mismatch`) | ac04 (exit 5, no branch, main unchanged); core.r6_revision_arms (tempo, part) |
| FR-006 one behaviour, no option | no flag added; revision_arms.h runArm takes `const mgl::Project& start` | MG-682 hash check: none recorded (research.md) |
| FR-007 output `start_revision` | studio_auto.cpp:824, schema :966/:970 | ac01 (equals main's head) |
| FR-008 draft starts at that version | studio_auto.cpp:801-802 | ac01 (merge preview takes nothing back) |
| FR-009 plan state kept | studio_auto.cpp:794-797 | ac01 (no plan question in the preview) |
| SC-001 | as FR-001 | ac01 |
| SC-002 | as FR-003 | ac02 |
| SC-003 | revision_arms.cpp:184 (the song's pad_bass_guard), :254-255 | ac03 |
| SC-004 | as FR-005 | ac04 |
| SC-005 planted | each mode's planted step (auto_revise_start.cmake:205, :253, :335, ac04 matching plan) | the four tests run against the pre-fix build: all fail |
| SC-006 | — | core.r6_revision_arms, backlog.r8_447.ac01, .ac02 pass |

Notes. The draft has a version only when a round improved the song (contracts/auto-revise.md); with main-01's KEYS
(bars 5-8, max_pitch 64) no round seed moves the highest note, so ac01 and the MG-2720 ac01 now use main-13's PAD
(bars 1-8, max_pitch 87, the case core.r6_revision_arms chooses), tests/r6/autonomy/cli/revise/pad-max-pitch.json. T001's
start-*.json inputs were not needed: the edit and the lock are made inside the test.
