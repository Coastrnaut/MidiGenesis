# Research: v4 target check range gate is parent-relative

## R1. Where the absolute gate comes from
- Decision: the v4 range row was set by `songRows` from the song's own range count (any cell fails). The parent rows are
  computed first, so a parent-relative `range` row placed in them must not be overwritten by `songRows`.
- Rationale: one place decides each row; `songRows` fills only rows a parent comparison did not set.
- Alternatives: a second row name (`range_edit`) was rejected: the gate reason list and codes stay as defined in §4.

## R2. Count notes, not cells
- Decision: the parent-relative comparison counts out-of-range notes per lane, not the (lane, bar) cells of the fault list.
- Rationale: §18.3 says "may not add an out-of-range note"; a second out-of-range note in an already faulty bar is a new
  note but not a new cell.
- Alternatives: comparing cells would let notes be added inside faulty bars unseen.

## R3. Same bounds for both songs
- Decision: both summaries use the bounds lookup of the range family (instrument, program, tuning), resolved per song.
- Rationale: the lane's instrument is the same in parent and child (a changed program fails the lanes gate anyway).

## R4. §9 effect
- Decision: the C0 identity rewrite can no longer be refused by range; the combined §9 rerun reports both eligible sets
  (the s9-mg3716 one and the recomputed one), as research §18.5 asks.
