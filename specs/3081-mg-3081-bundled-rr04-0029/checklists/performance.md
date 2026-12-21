# Performance Checklist: MG-3081

**Purpose**: requirements quality for the zoom frame budget | **Created**: 2026-12-21
`[x]` means the reviewer found the requirement well written; it does not mean the work is done.

- [x] CHK001 Is the start and the end of one frame defined? [Clarity, Clarifications]
- [x] CHK002 Are the song, the window, the input and the zoom range named? [Completeness, Clarifications, FR-002]
- [x] CHK003 Is the statistic (95th percentile, per run, number of runs) defined? [Clarity, FR-003]
- [x] CHK004 Is the rule for a busy machine stated, with the reason why it is fair? [Clarity, Clarifications]
- [x] CHK005 Is it required that missed runs are shown also when the check passes? [Coverage, FR-003]
- [x] CHK006 Is a skipped zoom step or an unpainted frame a failure? [Coverage, FR-002]
- [x] CHK007 Is it required that the picture and clicks stay the same? [Coverage, FR-004]
- [x] CHK008 Is what is not covered named (one million notes, hardware drawing, unoptimised builds)? [Scope, Edge Cases]
