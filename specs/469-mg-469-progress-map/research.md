# Research: MG-469 Progress map

Sources S843 (new), S622, S691 (reused); notes in docs/round3/research/mg-469-progress-map.md.

## R1 No percent

- Decision: each cell shows one stored status word, a symbol and exact task counts per status.
- Rationale: S843 - percent indicators belong to operations with a known duration; agent tasks have none. S622 - for a
  countable series, exact "n of m" style text informs without inventing time.
- Alternatives: percent bar from done/total (implies equal task size and a duration); animated indeterminate cells.

## R2 What is approved

- Decision: approved = the person's recorded approve move (waiting_approval -> succeeded by "user"); system or agent
  completion is draft.
- Rationale: acceptance "derived from actual tasks and approvals"; MG-357 lets the system/agents complete tasks
  directly (analysis tasks), which is not an approval.

## R3 Blocked propagation

- Decision: transitive over stored prerequisites (MG-358 graph), naming the first failing ancestor.
- Rationale: a task behind a failed ancestor cannot run until the person acts; showing it "queued" would hide that.
- Alternatives: direct prerequisites only (hides chains).

## R4 Keyboard grid

- Decision: QTableWidget (one tab stop, arrow keys between cells; S691), accessible text per cell = full label.
