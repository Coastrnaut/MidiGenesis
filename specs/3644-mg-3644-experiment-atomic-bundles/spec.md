# Feature Specification: Experiment atomic bundles, auto-split, generator add/remove and lane replace

**Feature Branch**: `feat/mg-3644-atomic-bundles`

**Created**: 2026-12-17

**Status**: Draft

**Input**: MG-3644 (ledger acceptance AC-1..AC-4) widened by owner decisions 171-173 (relayed by the lead,
2026-12-17): "i want music to be able to use the generators to add and remove notes", plus a second bundle entry kind,
"lane replace".

## Background

Music's agents run supplied alternatives to one parent chart through `midigenesis experiment PLAN.json` (plan schema
`mg.experiment/1`, the offline review runner). Each alternative is a **choice**; a choice holds a **bundle** of edits.
Three problems block Music today:

1. A choice with more than 512 edits is refused. A whole-lane octave move of a busy lane needs more.
2. On title 148 a multi-edit bundle was refused as an overlap that its final state does not have: the bundle was
   checked while its edits were applied one part at a time, and an earlier part made an apparent overlap with notes a
   later part moves.
3. A step may only change existing notes one to one. Generator output that adds or removes notes, or changes pitches,
   is refused by note-identity and note-count checks that are not acceptance guards (owner decision 171).

## Clarifications

### Session 2026-12-17 (autonomous defaults, recorded as reversible lead decisions)

- Q: What is the upper limit of a split choice? → A: 4096 entries, and separately 4096 expanded per-note mutations
  (FR-017). Larger choices are refused with the count named. (Round 6 counting fix: parts of 512 entries are a
  recording label; every scope is written once on its final notes, so nothing is applied part by part.)
- Q: In what order are parts formed? → A: The bundle's own order: part k holds edits 512(k-1)+1 .. 512k. Parts never
  reorder edits, and the order is recorded with the result.
- Q: Which overlaps count on the final state? → A: Two notes of the same lane and the same pitch where the later one
  starts before the earlier one is released, in the bundle's final chart. Overlaps that already exist in the parent and
  involve no edited note are not the bundle's fault and are reported, never refused (unchanged behaviour).
- Q: How are edits named in an overlap refusal? → A: By their 1-based positions in the bundle (and their part), with the
  lane, pitch, start tick and the earlier note's release tick.
- Q: What is a lane replace file? → A: A pinned JSON file `mg.lane.replace/1` holding, per lane code, the complete list
  of the lane's notes in absolute ticks (start, duration, pitch, velocity). The plan pins it with its SHA-256.
- Q: What happens to a note of a lane replace that crosses a section boundary? → A: It must equal a note of the parent
  that crosses the same boundary (those are kept as they are); any other crossing note is refused, named.
- Q: Which refusals are relaxed (decision 171)? → A: Only those that refuse a step because it adds or removes notes or
  changes the one-to-one match between old and new notes. The table under FR-012 lists every one. Locks, protections,
  plan-declared timing links, scope isolation, parent and scope digests, revocation and the acceptance guards stay.
- Q: Does a lane replace or a generator step skip acceptance? → A: No. Every scored result of such an entry also runs
  the independent acceptance (`accept.py`): RG7, the decision 154 rules including HD1, the E1 chain rule and decisions
  140 and 141. The acceptance verdict is attached to the row; a row whose acceptance verdict is not "strict pass" is not
  eligible.
- Q: How large may a lane replace file be? → A: At most 8 MiB, at most 16 lanes, and per section at most 4096 notes
  (the chart writer's existing per-section limit). Larger files are refused with the limit named.
- Q: Which acceptance options does the runner pass? → A: The plan's `keymap` when present (decision 140; without it the
  silent-key check is reported "not measured", as accept.py already does), the guards' default blocking switches, and no
  receipts folder. The runner never passes a report-only switch.
- Q: Which rows need the acceptance call? → A: Every scored row of a lane replace entry and every scored row whose
  writes added or removed notes. Index edits that change no note count keep today's flow (they are accepted later by
  Music's own accept step, unchanged).
- Q: Is there a new time limit for split or replaced choices? → A: No. The plan's existing time budget applies; a choice
  that runs out of budget is refused as today and leaves no state (FR-005).
- Q: Does a split or replaced choice change credit? → A: No. A choice is one row, one verdict and at most one credit,
  whatever its number of parts or lanes. Revocation and replay are unchanged.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A large choice runs as one step (Priority: P1)

Music supplies a choice of 1,000 edits (a whole-lane octave move). The runner splits it into two ordered parts of 512
and 488 edits, applies both and scores the result as one choice.

**Why this priority**: The 512 refusal forces Music to cut one musical decision into several unrelated choices.

**Independent Test**: Run a bundle of more than 512 edits on the dev fixture; one row comes back with its parts listed.

**Acceptance Scenarios**:

1. **Given** a bundle of 600 edits, **When** it is evaluated, **Then** it is applied as one step on its final notes
   and recorded in parts of 512 and 88 entries in bundle order: one row with `parts` = [512, 88] and the scores of the
   whole bundle.
2. **Given** a bundle of 4,097 edits, **When** it is evaluated, **Then** it is refused before any work, naming 4,097
   and the 4,096 limit.
3. **Given** a split choice that earns credit, **When** credit is recorded, **Then** exactly one credit exists for it.

---

### User Story 2 - Overlaps are judged on the final state (Priority: P1)

Music supplies a bundle whose edits swap two same-pitch notes, or move a note into a place another edit empties. Each
edit alone would overlap; the final chart does not.

**Why this priority**: The title-148 refusal blocked a valid step.

**Independent Test**: A synthetic swap on the dev fixture applies; a bundle with a true final overlap is refused with
the edits named.

**Acceptance Scenarios**:

1. **Given** a bundle that moves note A onto note B's old place and moves B away, **When** evaluated, **Then** it is
   scored (no overlap refusal).
2. **Given** a bundle whose final state has two same-pitch notes overlapping in one lane, **When** evaluated, **Then** it
   is refused with a reason naming the bundle positions of the edits involved, the lane, the pitch and both ticks.
3. **Given** a bundle whose later part fails (for example a stale scope), **When** evaluated, **Then** no output chart
   is written, the parent bytes are unchanged and no credit or recommendation names the choice.

---

### User Story 3 - Generators may add and remove notes (Priority: P1)

Music runs a generator or a chart-morph strategy that adds or removes notes in a lane, or changes pitches, and supplies
it as a step.

**Why this priority**: Owner decision 171.

**Independent Test**: A strategy step that adds notes and one that removes notes each produce a scored row whose added
and removed notes are listed.

**Acceptance Scenarios**:

1. **Given** a strategy morph whose output has more notes than its input, **When** applied, **Then** the extra notes are
   reported as added and the step is scored.
2. **Given** a strategy morph whose output lacks some input notes, **When** applied, **Then** the missing notes are
   reported as removed (reason `strategy`) and the step is scored.
3. **Given** a final pair whose attack counts differ from the parent, **When** accepted, **Then** the difference is
   reported (`attack_count_changed`) and does not by itself make the verdict inconclusive.
4. **Given** a step that changes a locked note or a protected event, **When** applied, **Then** it is still refused.

---

### User Story 4 - Lane replace entries (Priority: P2)

Music supplies the full notes of one or more lanes from generator output as a pinned file. The runner writes them into
every section of the lane, scores the result and runs the acceptance guards on it.

**Why this priority**: Owner decisions 172-173; lets whole-lane generator output be compared like any other choice.

**Independent Test**: A lane replace that adds, removes and repitches bass notes on the dev fixture is scored and
carries an acceptance verdict.

**Acceptance Scenarios**:

1. **Given** a pinned lane replace file whose digest matches, **When** its batch runs, **Then** the row is scored and
   carries `acceptance` with the accept verdict and codes.
2. **Given** a lane replace file whose bytes do not match the pinned digest, **When** the plan is read, **Then** it is
   refused before any work.
3. **Given** a lane replace note that crosses a section boundary and is not one of the parent's crossing notes, **When**
   applied, **Then** it is refused, naming the note.
4. **Given** a lane replace whose final lane has a same-pitch overlap, **When** applied, **Then** it is refused, naming
   the lane, pitch and ticks, and no output is written.
5. **Given** a batch mixing index edits and lane replace entries, **When** the plan is read, **Then** both are accepted
   within 4 batches of at most 50 entries.

### Edge Cases

- A bundle of exactly 512 edits stays one part; 513 makes two.
- A lane replace that leaves a lane identical to the parent produces the parent's bytes (identical MIDI, no gain).
- A lane replace naming an unknown lane code is refused. Drum lanes may be replaced (adding or removing hits); the
  index-edit rule that keeps a drum note's pitch fixed applies to index edits only, and added drum keys are judged by
  the acceptance silent-key guard (decision 140).
- A lane replace that leaves a section of the lane with no notes is refused for that section, named (a written section
  holds 1..4096 notes).
- A lane replace with zero notes for a lane is refused ("a lane replace keeps at least one note"); removing a whole lane
  is out of scope.
- A strategy that returns a note with an identity that is duplicated is treated as an added note, never as two copies
  of one input note.
- An omission diagnostic (remove one edit) of a split bundle may itself be refused for an overlap; that is reported as
  the diagnostic's status, never as the choice's.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A choice MAY hold 1..4096 entries. A bundle of more than 512 entries MUST be recorded as ordered parts of
  at most 512 entries in bundle order; the row MUST list the part sizes in `parts`. Parts are a recording label: the
  bundle is applied once per scope on its final notes (round 6 counting fix, lead decision recorded here).
- **FR-002**: All parts of a choice MUST be applied as one step: one row, one score, one verdict and at most one credit.
- **FR-003**: The overlap check for a bundle MUST run on the bundle's final chart. No check may refuse a bundle because
  of a state that exists only between two of its edits or parts.
- **FR-004**: A same-pitch overlap in one lane of the final chart that involves an edited or added note MUST refuse the
  choice with a reason that names the bundle positions (1-based, with part numbers) of the edits involved, the lane,
  the pitch, the later note's start tick and the earlier note's release tick.
- **FR-005**: If any part or lane of a choice fails, the choice MUST leave no partial state: no output chart, no cached
  step reused by another choice, no recommendation, no credit, and the parent bytes unchanged.
- **FR-006**: The chart writer MUST offer `midigenesis chart-replace REQUEST.json --base PARENT.mgchart --out NEW.mgchart`
  (request `mg.chart.replace/1`: dialect, the parent's SHA-256 and, per lane, the full notes in absolute ticks). It MUST
  write every section of each named lane as a preserved TAKE, keep the parent's notes that cross a section boundary,
  refuse any other crossing note by name, refuse a final same-pitch overlap by name, and write `--out` only when every
  check passes (atomic). Its answer MUST list, per lane, the added and removed notes.
- **FR-007**: `mg.experiment/1` morph batches MUST accept a second entry kind, `{"replace": {"path", "sha256"}}`, a
  pinned `mg.lane.replace/1` file. Batches MAY mix entry kinds; the cap stays 4 batches of at most 50 entries.
- **FR-008**: A lane replace MAY change pitches and add or remove notes. Its digest MUST be checked when the plan is read
  and again when it is applied. The file MUST be at most 8 MiB with at most 16 lanes and at most 4096 notes per
  section of a lane.
- **FR-009**: Every scored row of a lane replace entry, and of any choice that adds or removes notes, MUST also run the
  independent acceptance (`accept.py`) against the parent and the original; the row MUST carry `acceptance` (verdict,
  causes) and MUST NOT be eligible unless that verdict is "strict pass".
- **FR-010**: A chart-morph strategy whose output adds notes MUST report them as added; one whose output drops input
  notes MUST report them as omissions with reason `strategy`. Neither is refused for the change in note count.
- **FR-011**: The review readback of a strategy morph MUST compare the written lane with the writer's own answer
  (events written, omissions) instead of requiring equal pitch multisets and attack counts with the input.
- **FR-012**: The refusals changed under decision 171 MUST be exactly those in this table; all others stay.

  | Where | Refusal before | After |
  |---|---|---|
  | experiment.py choice entry | "each choice needs 1..512 specified changes" | 1..4096, split into parts (FR-001) |
  | review_queue.py job check | bundle of 1..512 changes | 1..4096 |
  | chart_review.py groups | "bundle needs 1..512 explicit changes" | 1..4096, parts recorded |
  | chart_review.py evaluate | "expanded bundle exceeds 512 changed or removed events" (policy bundles only) | `expanded_mutations_exceed_4096` for every kind, lane replaces included, counted gross (FR-017) |
  | chart_review.py apply (strategy morph) | "unexpected pitch or attack count change" | readback against the writer's answer (FR-011) |
  | chart-morph (C++) strategy | `chart.morph.identity` "Missing or duplicate source identity" / "Unaccounted input events" | added / removed notes (FR-010) |
  | experiment.py morph batches | "only supplied morph.changes are accepted" | also lane replace entries (FR-007) |
  | accept.py | "attack count changed against …" makes the verdict inconclusive | reported in the record only |

- **FR-013**: These checks MUST stay unchanged: locked and crossing notes, protection records and authorised spans,
  plan-declared locks and timing links, scope isolation ("prior edit changed another section"), parent and scope
  digests (stale refusals), drum pitch fixity for index edits, lane routing and MIDI layout readback, revocation, the E1 chain and every
  accept.py guard other than the attack-count line.
- **FR-014**: Credit, revocation and replay semantics MUST be unchanged; a replayed split choice MUST reproduce the same
  parts, bytes and scores.
- **FR-015**: Product code that orders notes MUST use stable ordering, and the chart writer stays free of Qt.
- **FR-017** (round 6 counting fix, Codex P5): The 4096 limit MUST apply to expanded per-note mutations of the whole
  choice, for every kind (indexed, policy, generator, lane replace), counted gross against the immutable parent:
  `changed` (a paired note whose pitch, onset, release or velocity changed counts once, with per-field totals beside
  it) + `added` + `removed`, never netted. Pairing is the indexed readback where every changed event is mapped, else
  onset within 2 ticks with the same pitch first; pairings decided among several candidates are counted as
  `ambiguous_matches`. The declared count (distinct indexed events; a policy's declared indices or its whole scope) MUST
  be checked before any write, and the assembled count before any scoring; over the limit the choice is refused
  `expanded_mutations_exceed_4096` with the counts named and nothing kept. Two entries that set the same field of the
  same event to different values MUST be refused as conflicting writes, naming both positions; exact repeats merge
  once, and entries touching different fields of one event merge into one change. The row MUST carry `cost` and the
  `mg.mutation_cost/1` block (schema, kind, parent_sha256, wire entries/parts/limit, per_entry, expanded counts, field
  totals, lanes_touched, limit, within_limit, ambiguous_matches, method, expansion_ratio, legacy writer counts, commit
  with one commit and no intermediate credit); the run record MUST carry the summed cost per batch (`batch_costs`).
- **FR-016** (owner decision 181): Every result row of `mg.experiment/1`, and every verified entry and finalist drawn
  from it, MUST carry `category`: `"171-add-remove"` when the choice adds or removes any note against the parent,
  counted gross (eng-r7-p4: adding one note and removing another is both, never netted, also across lanes; a paired
  note that only changed is neither), otherwise `"171-none"`. The row carries `category_added` and `category_removed`
  beside the label. The single definition is `review_evidence.category_181(added, removed)` (with
  `category_181_record` for the label and both counts), which other features import. Such a choice counts when every rule passes; the label is never dropped.

### Key Entities

- **Choice**: one supplied alternative to the parent; one row, one verdict, at most one credit.
- **Bundle**: the ordered edits of a choice (index edits, policies, or a lane replace).
- **Part**: up to 512 consecutive edits of a bundle, in bundle order.
- **Lane replace file** (`mg.lane.replace/1`): per lane code, the complete absolute-tick notes; pinned by SHA-256.
- **Replace request** (`mg.chart.replace/1`): what the chart writer receives for a lane replace.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: A 1,000-edit choice on the dev fixture returns one scored row with two parts, where it was refused before.
- **SC-002**: The synthetic title-148-style swap applies; a synthetic true overlap is refused with all involved edit
  positions named (2 of 2 named).
- **SC-003**: In a forced failure of the last part, 0 output charts, 0 credits and 0 recommendations exist for the choice,
  and the parent's SHA-256 is unchanged.
- **SC-004**: An added-notes and a removed-notes generator step each produce a scored row listing their added or removed
  notes.
- **SC-005**: A lane replace that adds, removes and repitches notes is scored and carries an acceptance verdict; a
  lane replace with a crossing or overlapping note is refused by name.
- **SC-006**: Every existing experiment, review and lifecycle test still passes.

## Assumptions

- The dev fixture `tests/fixtures/chart/funk-002.mgchart` is enough to build synthetic cases; Music's private charts are
  never read into tests or committed.
- The runner stays the offline review runner; the C++ lifecycle controller (`mg.experiment.controller/1`) is unchanged
  because it receives observations, not edits.
- The independent acceptance needs the original pair; a plan without `original` uses the parent as the original for the
  acceptance call (recorded in the row).
- Python stays thin (owner 2026-12-06): the lane writing and final-state checks live in the Qt-free C++ chart writer.
