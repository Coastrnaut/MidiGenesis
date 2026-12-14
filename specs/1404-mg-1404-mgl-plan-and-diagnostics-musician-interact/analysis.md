# Specification analysis (speckit-analyze), 2026-12-13

| ID | Category | Severity | Location | Summary | Recommendation |
|----|----------|----------|----------|---------|----------------|
| A1 | Conflict | MEDIUM | FR-001, MG-1519 FR-002 | A bar with its own intensity can leave the velocity curve by more than one step | Decided in the clarifications: the bar counts last; T004 checks it, and the test of MG-1519 uses no bar levels |
| A2 | Coverage | MEDIUM | FR-005 | A named scale with fewer than seven notes meets engines that expect seven | T007 uses blues (six) and a scale with five notes |
| A3 | Coverage | LOW | T003 | A region that is made again alone is not checked against the promises | The plan check runs on the whole song at the next compile; named here, no task |

Coverage: FR-001 to FR-003 T004 T005 T006; FR-004 T001 T002 T003; FR-005 T007 T008; FR-006 T001 T002 T005 T007 T008 T009; FR-007 T009;
SC-001 T001; SC-002 T004; SC-003 T009. Requirements 7, tasks 11, coverage 100%. Constitution: no conflict. Critical issues: 0.

## Coverage of every MUST, 2026-12-13

Tests: backlog.cap_0108.ac01_control_attribute_bar_level (A), .ac02_declare_intended_range_drum_map_lock (B), .ac03_separate_scale_vocabulary_key_mode (C). Written, not run.

| MUST, each half | Where in the test |
|---|---|
| FR-001 intensity and polyphony for one bar and for a range | A: BAR 3, BARS 2..3 with both words |
| FR-001 values and bars outside the range are refused | A: ten refusals |
| FR-002 intensity changes only velocities | A: same places, velocity times 0.85, also after ENERGY and VELOCITY; 0.5 changes nothing |
| FR-002 polyphony changes only number and ends | A: velocities and places of all other notes; the note held from the bar before |
| FR-002 other bars do not change | A: all other bars of three tracks |
| FR-003 at most n together, drums excepted | A: 1 and 2 voices in the song, 1 to 4 in the function; drums stay |
| FR-003 the outer notes stay longest, a held note ends | A: pitches of the chord; the held note ends at 2400 |
| FR-004 drum notes and leap are declared and checked, also exact and locked notes | B: PATCH notes, a locked track |
| FR-004 each break is a warning with its bar, notes stay | B: text with bar 2 and bar 3; tracks equal; 32 breaks |
| FR-005 the engines and the steps of MG-1409 use the scale | C: engine notes differ; C D G in A blues |
| FR-005 DEVELOPMENT uses the scale | C: every note of a sequence in A blues is in that scale (T012) |
| FR-005 the finished song keeps the key | C: key and key changes equal those of the plan without SCALE (T013) |
| A2 a scale of five notes | C: A minor pentatonic (T015) |
| FR-004 the same note several times in a bar | B: one warning with the number (T014) |
| FR-005 chord numerals and key changes use the key | C: chords equal; key changes at bars 3 and 4 |
| FR-006 reading and writing keeps all words | A, B, C: keptInBothForms |
| FR-007 plans without the words stay | core.mgl_theme_follow, core.mgl_directives and core.mgl_modulate_key compare older plans with fixed hashes |
| SC-001 to SC-003 | as FR-004, FR-002 and FR-007 |

1 task added (T012).
