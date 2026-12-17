# Feature Specification: Directive-to-occurrence edit trace (mg.edit.trace/1)

**Feature Branch**: `feat/mg-3649-factory-next`

**Created**: 2026-12-17

**Status**: Draft

**Input**: User description: "MG-3649: every chart-morph, chart-write and chart-replace result carries mg.edit.trace/1
linking each directive (op, request index, lane, section) to the concrete note occurrences it changed, with before and
after pitch, onset, duration and velocity, and one stable occurrence id joining the scope index, the review_evidence
event_id, the MG-3595 note trace and the events MIDI id. Reverted or trimmed occurrences appear with a reason. Experiment
and morph rows embed the trace and coverage receipts count changed occurrences from it (gross). A planted fixture proves
add, remove, repitch, move, revert and trim are each traced; deterministic bytes. docs/cli/README.md documents the
schema." (owner decision 193, 2026-12-17; eng-r7 assessment p3: four unlinked id schemes; needed before R2.)

## Context

Four id schemes describe the same notes and none links to the others:

- the **scope index**: the 1-based position of a note in a chart-extract request (`notes[i-1]`);
- the **review event id**: the review evidence's fingerprint of a scope sha256, index and note;
- the **MG-3595 note trace**: the key of the written event, placement, repeat and derivation that made the note;
- the **events MIDI id**: `midigenesis events`' id of a note in the exported bytes (track name, onset, pitch,
  occurrence).

A reader of an experiment row cannot say which directive moved which note, or tell a silent revert from a no-op.

## Clarifications

### Session 2026-12-17

Resolved with documented defaults (autonomous run, recorded as reversible lead-agent decisions):

- Q: Is the trace always written or only on request? → A: Always, on every successful chart-morph, chart-write and
  chart-replace result (AC-1 says "every"). It is an added result field; no existing field changes.
- Q: Which tick frame do before/after use? → A: Absolute song ticks (as `events` and the MIDI ids use). The scope index
  still points into the section-relative extraction.
- Q: How are a morph's notes paired when a changed onset re-sorts them? → A: By the morph's own input index (note i of
  the request becomes note i of the proposal). Re-sorting never breaks a pair. The `events` pairing is used only where
  no index exists (chart-write and chart-replace).
- Q: Which directive owns a note when one morph op touches many notes? → A: The single op directive (index 0). With
  explicit `changes`, each change is its own directive. Notes the policy changed beyond them belong to a `policy`
  directive listed after them.
- Q: What do MCP chart tools return? → A: The same result object, so the trace appears there too. The tool output
  schemas are widened by the one optional `edit_trace` field (goldens refreshed, nothing else changes).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every edit names what it changed (Priority: P1)

A researcher runs chart-morph, chart-write or chart-replace. The result's `edit_trace` lists, per directive, every note
occurrence that directive added, removed or changed, with before and after onset, duration, pitch and velocity. Each
occurrence carries one occurrence id and the other three ids it joins.

**Why this priority**: Without the link no experiment can claim which op changed the scored notes (eng-r7 p3).

**Independent Test**: Morph the dev funk fixture's bass in section 1 with explicit changes (one repitch, one move, one
velocity change). The trace has three `changed` occurrences, each with the request index of its change, the changed
fields and the before/after values. Its ids equal the extraction index, the MG-3595 trace key and the `events` ids of
the before and after MIDI.

**Acceptance Scenarios**:

1. **Given** a chart-morph with explicit changes, **When** it succeeds, **Then** `edit_trace.directives[k]` names op
   `changes`, request index k, lane and section. Each changed occurrence lists `changed_fields` and before/after values.
2. **Given** a chart-write that adds and removes notes, **When** it succeeds, **Then** the trace lists the added
   occurrences (before null) and removed occurrences (after null). Pairs the events pairing explains (same onset and
   pitch class, one note at an onset, a 1-2 tick move) are listed as changed.
3. **Given** a chart-replace over two scopes, **When** it succeeds, **Then** each scope's trace is under that scope,
   and the directive's request index is the scope's position in the request.
4. **Given** the same request twice, **When** run, **Then** the trace bytes are identical.

### User Story 2 - Nothing is undone silently (Priority: P1)

A morph whose re-pitch is reverted on a locked overlap, a same-pitch trim, a policy omission or a strategy removal lists
every such occurrence with its reason. An occurrence that ended unchanged because it was reverted is never missing.

**Why this priority**: AC-2 of the ledger; silent reverts were how the reported no-ops hid.

**Independent Test**: A planted in-place re-pitch with a locked overlap and a same-pitch trim: the trace has a
`reverted` occurrence with reason `locked_overlap` and a `trimmed` one with reason `same_pitch_trim`.

**Acceptance Scenarios**:

1. **Given** a re-pitch reverted on a locked overlap, **When** traced, **Then** the occurrence has kind `reverted`, the
   reason and the attempted after values.
2. **Given** a same-pitch trim, **When** traced, **Then** kind `trimmed` with the reason and the trimmed duration.
3. **Given** a policy or strategy removal, **When** traced, **Then** kind `removed` with the omission reason.

### User Story 3 - Rows and receipts use the trace (Priority: P2)

Review evidence blocks (morph and experiment rows) embed the trace. Each indexed event carries its occurrence id. A
coverage receipt counts changed, added and removed occurrences from the trace, gross and never netted, when a block has
one. A block without one is counted as before.

**Independent Test**: A review block with a trace of 2 changed, 1 added and 1 removed occurrence on the lead gives lead
counts changed 2, added 1, removed 1 and lists the 4 occurrence ids. A reverted occurrence is not counted as changed.
A trimmed occurrence counts as changed with its real changed fields (the note did change and was then cut).

**Acceptance Scenarios**:

1. **Given** a morph proposal with `edit_trace`, **When** the review row is built, **Then** the block holds the
   trace and every indexed event has `occurrence_id`.
2. **Given** a block with a trace, **When** coverage counts it, **Then** counts come from the trace occurrences (gross).
   `reverted` occurrences are not counted as changed. A `trimmed` occurrence counts as changed with its changed fields.

### Edge Cases

- A note straddling the section boundary (preserve mode) is locked. It is never an occurrence of the section's trace.
- Two identical notes (same onset, pitch, duration, velocity) are told apart by their occurrence ordinal, as the events
  id is.
- An unresolved pair (ambiguous for the pairing) is listed as one removal and one addition with `paired: false`. It is
  never counted as unchanged.
- A drum lane: pitches are fixed; changes are velocity, onset or duration only.
- A no-op result has an empty `occurrences` list and keeps its `no_op` record.
- A note with no MG-3595 trace (a literal or an import trim) has `trace_key: null`, never a made-up key.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** chart-morph, chart-write and chart-replace results MUST carry `edit_trace` (`schema: "mg.edit.trace/1"`):
  dialect, lane, section (1-based), begin/end tick, scope_sha256 (the extraction scope digest when the request has one,
  else null), before and after source sha256, directives and occurrences.
- **FR-002** A directive is {index (from 0), op, request_index, lane, section}. op is:
  - for chart-morph, the strategy name, `policy`, `input_policy` or `changes` (one directive per explicit change, its
    request_index the position in `changes`);
  - for chart-write, `write`;
  - for chart-replace, `replace`, one per scope with request_index the scope's position.
- **FR-003** An occurrence is {occurrence_id, kind, directive, before, after, changed_fields, paired, reason, ids}. kind is one
  of `added`, `removed`, `changed`, `reverted` or `trimmed`. before/after are {onset (absolute tick), duration, pitch,
  velocity} or null; changed_fields is ordered onset, duration, pitch, velocity. Unchanged notes are counted
  (`unchanged`), not listed.
- **FR-004** ids MUST be:
  - `scope_index`: the 1-based index in the extraction order of the before notes, or null for an added note;
  - `trace_key`: the MG-3595 trace key of the before note (the after note for an added one), null when none;
  - `midi_before` and `midi_after`: the `events` ids of the note in the before and after MIDI bytes, null on the
    absent side;
  - `occurrence_id`: `midi_before` when present, else `midi_after`.
  The review event id is derived from scope_sha256 and scope_index by review evidence, which records it beside
  occurrence_id.
- **FR-005** Before and after notes are paired by explicit index where the operation knows it (the morph's note list),
  else by the `events` pairing (exact id, then same onset and pitch class, one note at an onset, a unique 1-2 tick
  move). Unresolved notes are listed as removed and added with `paired: false`.
- **FR-006** Reverted re-pitches (`repitch_reverted`), same-pitch trims (`repitch_trims`), policy omissions and
  strategy removals MUST be listed with their reason. A reverted occurrence's after is the attempted value.
- **FR-007a** Each trace carries `counts` {unchanged, added, removed, changed, reverted, trimmed}. A note is counted
  once, in the first applicable kind in the order reverted, trimmed, changed, added, removed.
- **FR-007** The trace MUST be deterministic: the same request gives byte-identical trace JSON. Directives and
  occurrences are ordered by directive, then onset, pitch and occurrence id.
- **FR-008** The review rows (each evidence block of a morph, bundle or replace step) MUST embed the result's
  `edit_trace` and add `occurrence_id` to each indexed event and omission (joined by scope_index). review_evidence.py
  itself is unchanged, so accept.py's rule hashes (which hash review_evidence.py) stay the same.
- **FR-009** Coverage MUST count a block with a trace from its occurrences: per changed field, added and removed,
  gross; the lead's changed, added and removed counts and occurrence ids. A `reverted` occurrence is never counted
  as changed (its note ended as it was). A `trimmed` occurrence is a changed one whose duration the same-pitch trim
  cut, and counts with its changed fields.
- **FR-010** A planted fixture test MUST trace add, remove, repitch, move, revert and trim, each at least once, and
  check deterministic bytes over two runs.
- **FR-011** docs/cli/README.md MUST document the schema.
- **FR-012** The trace is computed in the Qt-free core, with no network and no other program.

### Key Entities

- **Edit trace** (`mg.edit.trace/1`): one scope's directives and occurrences.
- **Directive**: one requested operation.
- **Occurrence**: one note the directive touched, with its four joined ids.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** 100% of the six planted edit kinds (add, remove, repitch, move, revert, trim) appear in the trace with the
  right kind and directive.
- **SC-002** For every listed occurrence, its ids resolve: scope_index to the extraction note, trace_key to the MG-3595
  trace and midi ids to the `events` listing of the before/after MIDI. Checked on the fixture.
- **SC-003** Two runs of the same request give byte-identical traces.
- **SC-004** A coverage receipt over a traced block counts exactly the trace's changed (including trimmed), added and
  removed occurrences, and no reverted one.

## Assumptions

- MG-3645 (repitch_reverted, repitch_trims) and MG-3647 (coverage receipts) are on proto/1217 and are read as they are.
- "Experiment and morph rows" are the review rows chart_review.py builds from each step's result (used by experiment.py
  and morph.py); the runner needs no other change.
- The occurrence id reuses the `events` MIDI id, so no fifth id scheme is introduced.
- accept.py needs no change. It reads review rows (an extra block field is ignored), and its rule hashes cover accept.py
  and review_evidence.py, neither of which changes, so no binding or stamp changes.
