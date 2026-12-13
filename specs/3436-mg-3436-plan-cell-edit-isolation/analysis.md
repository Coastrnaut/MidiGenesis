# Analysis: MG-3436

## 2026-12-13

Checked again after the code was written.

Checklist: 9 of 9 and 16 of 16 items read again against spec.md and contracts/cell-scope.md and met. One thing the
requirements do not say: what a cell whose bars lie after the end of the song means. That is settled under converge,
in an amendment. There was no analysis.md for this feature before today: the analyze step had left no record.

Analysis: 7 of 7 requirements and 3 of 3 success criteria are covered by tasks (FR-006 is a statement about what the
result means; it stands in the test's header and needs no task of its own). All six files the plan names exist. No
conflict with the constitution. T008 is open on purpose: it is the test run.

Converge: 7 requirements, 4 edge cases and the compiler steps after the cells read (drum feel, merge with a base song,
ids, patches, song end). None of them carries a change from one cell into another; the feel of the drums is drawn per
drum and place in the bar, so a drum cell stays apart too, though the tests have no drum track. One gap in wording: a
cell after the end of the song; amendment 001 says what it means, with a test case. No command uses TRACK:BARS yet:
that is MG-3437, which is not in this branch. Nothing was run.
