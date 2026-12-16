# Analysis: spec, plan and tasks of MG-1385

| ID | Category | Severity | Location | Summary | Disposition |
| --- | --- | --- | --- | --- | --- |
| A1 | Ambiguity | LOW | spec title and text | "trajectory" in the request, "section line" in the spec | accepted; the code and contract use "trajectory", the window says "By section" |

Coverage: FR-001 T003, T004; FR-002 T002, T003; FR-003 T005, T006; FR-004 T004; FR-005 T004, T006; FR-006 T004; FR-007 T003.
7 of 7 requirements have a task. No conflict with the constitution. 0 critical, 0 high, 0 medium, 1 low.

## 2026-12-13

Checked again after the code was written.

Checklist: all ticks read against the spec and confirmed. Analysis: 7 of 7 requirements have a task; no contradiction.
Code: each section is cut out and measured alone, a missing value always carries its reason, the drawing leaves a gap,
and at most eight metrics are shown with the rest counted. No open gap was found.

The list of controls has moved to `tools/repo_check/data/ux/capability-map.md`. T010 stays open: the tests were never
run and nobody has tried the window by hand.

Converge, run once more on its own: 7 requirements, 6 scenarios and 7 edge cases against the code, no new task. One
limit that the first reading did not name: a section in which only a long note from before rings on counts as a
section without notes, because a section is measured from the notes that start in it (decided in research.md). The
panel then says "no notes in this section".

Read again on 2026-12-13 with the rule that each half of every MUST has a test of its own (all in
sectionTrajectoryUnmeasured). Covered before: FR-001, FR-003 (words and no drawn point), FR-004 (both halves), FR-007
(no event is written by comparing or reading). Missing until today, now added: FR-002 that the changed section really
differs, so a value of the whole song in every cell would fail; FR-005 that versions are told apart by shape and line,
said in words, and that the section table and the drawing follow the arrow keys; FR-006 same units and names as the
upper table and no total, rank or judgement. No fault in the code was found. Two edge cases still have no test: a song
without sections, and a drawing in which nothing could be measured. Written, not run.
