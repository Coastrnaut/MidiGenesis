# Analysis: MG-1395

## 2026-12-13

Checked again after the code was written.

Checklist: 6 of 6 items in length.md and all items in requirements.md read against the spec; all are met, no tick
changed. One thing the list does not ask: the assumption "length is counted in bars, not in seconds" is older than
MG-1645, which added --duration. Both can stand: this feature is about bars only.

Analysis: FR-001 T001, T003; FR-002 T003; FR-003 T001; FR-004 T004; FR-005 T002; FR-006 T001, T006. 6 of 6
requirements have a task, every named file exists, no contradiction between spec, plan, tasks and contract, and none
with the constitution. 0 critical, 0 high, 0 medium, 0 low.

Converge: 6 requirements, 4 scenarios and 4 edge cases read in song.cpp, main.cpp, package.cpp and the test; no new
task. Every section keeps at least one bar, the length is checked by the engine before anything is written, and the
saved settings hold it. Added later and read as well: --duration of MG-1645 uses the same field and is refused
together with --bars. T006 stays open: nothing was run, and nobody has listened to a song whose sections were
shortened to one bar.

Read again on 2026-12-13 with the rule that each half of every MUST has a test of its own. FR-004 was covered (exit
code, name and no file). Missing until today, all in cli.generate.length_and_metre: FR-001 the two ends of the range
as accepted values (one bar per section, 2048 bars); FR-002 the ends of the metre range as accepted values and a
denominator outside it; FR-003 the order of the sections, the minimum of one bar and the share of the length (only the
sum and the number of sections were compared); FR-005 the metre in the saved settings. FR-006 (byte-identical without
the options) is held by governance.r8_musical_baseline, which compares generated songs with recorded hashes. No fault
in the code was found. Written, not run.
