# Analyze report: MG-1012 (recorded per PM process 2026-12-09)

Run of /speckit-analyze on spec.md, plan.md, tasks.md and contracts/repro-manifest.md after /speckit-tasks.

| ID | Category | Severity | Location | Finding | Disposition |
|---|---|---|---|---|---|
| A1 | Ambiguity | MEDIUM | spec FR-008, SC-003 vs contract T11 | "default configure has the option OFF" asked for a configure, but the planted test (T11) checks the source declaration and the repro block | Fixed: FR-008 and SC-003 now say the option is declared OFF in the source and the block adds no optimisation, /fp or warning flag |
| U1 | Underspecification | LOW | spec Clarifications (excluded files) | Excluding *.txt and *.log could hide a shipped text file | Accepted: the shipped bin-root has only .exe/.dll files; any other shipped file type (e.g. qt.conf) is not excluded and is hashed. No change |
| I1 | Inconsistency | LOW | plan §4 vs MG-1011 contract | The new repro-release job must keep build.ci_signal_policy green (no job-level continue-on-error, not a recorded test job) | Covered by T013 (rerun of the MG-1011 check); no change |
| C1 | Coverage | none | FR-001..FR-011, FR-003a | Every requirement maps to a task: FR-001/002 T005-T006; FR-003/003a T008; FR-004 T009; FR-005 T007; FR-006 T010-T011; FR-007 T005; FR-008 T002-T004; FR-009 T012; FR-010 T015 (no file touched); FR-011 T015 | - |
| K1 | Constitution | none | all | I (default OFF, Windows outputs unchanged), II (local files only), V (test first, T004), VI (scan informs, compare decides; WIN localisation disclosed), VII (no absolute paths/time in manifests) | No issue |

Metrics: requirements 12, tasks 15, coverage 100%, ambiguities 1 (fixed), duplications 0, critical 0.

Next action: proceed to /speckit-implement.
