# Feature Specification: Chart tools record the catalogue generator id in the edit trace

**Feature Branch**: `feat/mg-3692-trace-generator`

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-3692 (research review of MG-3691, item 3c; lead allocation 2026-12-18). Ledger acceptance: "AC-1: when a
chart edit's notes come from a catalogue generator strategy, the MG-3649 trace records the strategy id and catalogue
version for each generated note span. AC-2: MG-3691 labels such a step gen171 from the trace alone; a hand edit or
policy editor (input_policy) never carries a generator id. AC-3: old traces without the field read as none, unchanged.
AC-4: planted tests for write, replace and morph; no Music number moves for steps registered before the MG-3691 cut."
Scope: the chart-write, chart-replace and chart-morph traces (Qt-free core).

## Background

The chart tools write an edit trace (`mg.edit.trace/1`, MG-3649) for every chart edit. It lists the directives of the
edit (for chart-morph the catalogue strategy it ran, explicit changes, a policy or an input policy; for chart-write the
single op `write`; for chart-replace `replace`) and, per note occurrence, which directive produced it. MG-3691 derives
the decision-171 label of a review step from these traces: a directive whose op is not one of `write`, `replace`,
`changes`, `policy` and `input_policy` counts as a generator, and its op is the generator id.

Generator output often reaches a chart through chart-write or chart-replace (for example `generate --fit-parent` or
`preview` output written into a lane). Those traces say `write` or `replace`, so the step is labelled `none` and the
decision-171 allowance cannot be earned. Morph traces name the strategy only by its id, with no version, so a reader
cannot tell which catalogue produced a note.

## Clarifications

### Session 2026-12-18

- Q: How does chart-write know that its notes came from a generator? → A: The request says so. chart-write and
  chart-replace accept an optional `generated` list: each entry names a catalogue strategy and the 1-based indices of the
  request's notes it produced. The tool checks the strategy against the built-in catalogue and records it. It does not
  run the generator again (that would need the generator's full fit context). The trace marks such a span
  `basis: "declared"`, and chart-morph marks the strategy it ran itself `basis: "ran"`, so a reader can weigh the two.
- Q: Which "catalogue version"? → A: Both the strategy's own registered version and a digest of the whole built-in
  catalogue (every strategy id and version, the same key the reproducibility manifest hashes). A generated span records
  `{strategy, strategy_version, catalogue_sha256, basis}`.
- Q: What is a "generated note span"? → A: The set of occurrences one generator directive produced in one lane and
  section. Each such directive carries the generator object, and each occurrence it produced (added, changed, trimmed,
  or removed as the generator's omission) carries the generator id text `strategy@version`.
- Q: Which ids may be declared? → A: Only registered, enabled catalogue strategies. Policy editors that are not catalogue
  strategies (`silence`, `transpose` and the like), the non-generator ops (`write`, `replace`, `changes`, `policy`, `input_policy`) and
  unknown ids are refused with `chart.write.generator` (chart-replace: `chart.replace.generator`). A name that is both a policy
  editor action and a registered catalogue strategy (for example `ax_register_exchange`) is a catalogue strategy.
- Q: Does a trace with no generator change? → A: No. A trace with no generator directive is byte-identical to today's;
  the new fields appear only on generator directives and their occurrences. Old trace files are never rewritten.
- Q: In a write where every note is declared generator output, what produced the removed parent notes? → A: The
  generator that declared the first span: the write has no separate `write` directive then, so the removal is the
  generator's (a full regeneration of the lane). When some notes are not declared, a `write` directive stays and owns
  the undeclared notes and the removals.
- Q: Does this change how MG-3691 judges anything? → A: No reader change here. MG-3691's reader (op-based) already treats
  a directive whose op is a strategy id as a generator, so it labels such a step from the trace alone. Steps registered
  before the MG-3691 cut have no such traces and keep their numbers.
- Q: What do chart-replace indices count? → A: Positions in that entry's `notes` list as the request gives them (from
  1), before the tool sorts or splits them by section. A declared note that is a kept parent crossing note is not
  written and so is not traced; it counts in `declared_notes` but not `traced_notes`.
- Q: Does the result outside the trace change? → A: No. Only the trace gains the generator fields; the chart-write and
  chart-replace results otherwise stay as they are, so the result and the source bytes of a declared write equal those of
  the same write without the declaration.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Generator output written through chart-write is traced as generator output (Priority: P1)

Music writes a generator's fitted output into a lane with chart-write and declares which notes came from which
catalogue strategy. The trace names that strategy and its version on those notes, so the review can label the step
gen171 without a separate registration.

**Why this priority**: Without it the decision-171 allowance cannot be earned for written output (research review 3c).

**Independent Test**: plant a chart, write a section whose notes are all declared as one strategy's output; the trace
has one directive whose op is the strategy id with the generator object, and every added or changed occurrence carries
`strategy@version`.

**Acceptance Scenarios**:

1. **Given** a chart-write request whose `generated` list covers every note with strategy S, **When** it is written,
   **Then** the trace's only directive has op S and `generator {strategy S, strategy_version, catalogue_sha256, basis
   declared}`, and each occurrence carries `generator` "S@version".
2. **Given** a request that declares only some notes, **When** it is written, **Then** directive 0 stays `write` and
   owns the undeclared notes and removals; the declared notes belong to the strategy's directive.
3. **Given** a request that declares an unknown id, a policy editor such as `silence`, a non-generator op such as
   `input_policy`, an index out of range or a note declared twice, **When** it is written, **Then** it is refused with
   `chart.write.generator` and nothing is written.
4. **Given** a request with no `generated` list, **When** it is written, **Then** the result and trace are
   byte-identical to before.

---

### User Story 2 - chart-replace carries the declaration per lane or scope (Priority: P1)

A chart-replace entry (lane or scope) may carry the same `generated` list for its notes. Each section write it makes
traces the declared notes with the generator.

**Independent Test**: replace one scope with notes all declared as strategy S; the scope's trace has op S (not
`replace`) on the generator directive and `replace` only when undeclared notes remain.

**Acceptance Scenarios**:

1. **Given** a scope entry with `generated` covering all its notes, **When** replaced, **Then** the scope's trace has
   the generator directive and no `replace` directive.
2. **Given** a lane entry spanning two sections with a declaration covering notes in both, **When** replaced, **Then**
   each section's trace carries the generator for the notes that fall in it.
3. **Given** an entry with an invalid declaration, **Then** it is refused with `chart.replace.generator`.

---

### User Story 3 - chart-morph names the strategy and version it ran (Priority: P2)

chart-morph already records the strategy id as the directive op. It now also records the generator object
(`basis: "ran"`) and the generator id on each occurrence that strategy produced. Policy, input-policy and explicit-change
directives never carry one.

**Independent Test**: morph a lane with a catalogue strategy and with an input policy; only the strategy's directive and
its occurrences carry the generator.

**Acceptance Scenarios**:

1. **Given** a morph with a catalogue strategy, **Then** its directive carries `generator {..., basis ran}` and its
   added, changed, trimmed and strategy-omitted occurrences carry `strategy@version`.
2. **Given** a morph with only an input policy or explicit changes, **Then** no directive or occurrence carries a
   generator and the trace is byte-identical to before.
3. **Given** a morph with a catalogue strategy plus explicit changes, **Then** only the strategy's directive and its
   occurrences carry the generator; the `changes` directives and their occurrences do not.

---

### User Story 4 - The review reads it from the trace alone (Priority: P2)

MG-3691's reader labels a declared-generator write step gen171 from the trace alone, and a hand edit or input-policy step
`none`. Old traces read as none.

**Independent Test**: feed a planted write trace with a declared generator to MG-3691's provenance function (on its
branch) and get gen171; feed a write trace without a declaration and get none.

**Acceptance Scenarios**:

1. **Given** the planted write trace of Story 1, **When** MG-3691's `gen171_provenance` reads it, **Then** the label is
   `gen171` with generator S.
2. **Given** an old trace (no generator fields), **Then** it reads as before (none for write, replace, changes, policy,
   input_policy).

### Edge Cases

- A declared note that the writer changes on the way (for example a boundary policy) and so is not found in the result
  stays with the `write` directive; the generator directive reports `declared_notes` and `traced_notes` counts.
- A write whose declaration covers zero notes (empty `notes` list) is refused.
- Two entries naming the same strategy are allowed (two spans), each its own directive.
- Disabled catalogue strategies are refused (they cannot have produced the output in this build).
- chart-replace entries keep their strict field sets: `generated` is the one new optional field.
- A declared replace note that is a parent crossing note is kept, not written, and not traced (`declared_notes` counts
  it, `traced_notes` does not).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: chart-write MUST accept an optional `generated` list of `{strategy, notes}` entries; `notes` is a
  non-empty list of distinct 1-based indices into the request's `notes`, and no index may appear in two entries. A
  request (or replace entry) holds at most 64 entries.
- **FR-002**: A declared strategy MUST be a registered, enabled catalogue strategy. Unknown ids, policy editors that are not catalogue strategies, the
  non-generator ops and disabled strategies MUST be refused (`chart.write.generator`, `chart.replace.generator`) with
  nothing written.
- **FR-003**: Each declared entry MUST become its own trace directive whose op is the strategy id and which carries
  `generator {strategy, strategy_version, catalogue_sha256, basis: "declared", declared_notes, traced_notes}`.
- **FR-004**: Each occurrence whose after note is a declared note MUST belong to that entry's directive and carry
  `generator` "strategy@version". When every request note is declared, the write MUST have no `write` directive and the
  removed parent notes belong to the first entry's directive; otherwise directive 0 stays `write`. Every occurrence that belongs to a
  generator directive carries its generator id, removals included.
- **FR-005**: chart-replace lane and scope entries MUST accept the same optional `generated` list (indices into the
  entry's notes) and pass the declared notes of each section to that section's write; the scope trace keeps the
  generator directives, and its `replace` directive appears only when undeclared notes remain.
- **FR-006**: chart-morph MUST add `generator {strategy, strategy_version, catalogue_sha256, basis: "ran"}` to the
  directive of the catalogue strategy it ran and `generator` "strategy@version" to each occurrence of that directive
  (added, changed, trimmed, reverted, or removed with reason `strategy`).
- **FR-007**: Directives with op `write`, `replace`, `changes`, `policy` or `input_policy` and their occurrences MUST
  never carry a generator.
- **FR-008**: A trace with no generator directive MUST be byte-identical to the trace the same request gives today. A declared write MUST produce the same source and MIDI bytes as the same write without the
  declaration; only its trace differs.
- **FR-009**: `catalogue_sha256` MUST be the sha256 of the built-in catalogue key (each strategy `id@version;` in
  registry order, disabled strategies included), the same value the reproducibility manifest's `catalog.sha256` gives.
- **FR-010**: The MCP chart-write and chart-replace input schemas and the CLI docs MUST describe `generated`.

### Key Entities

- **Generator object**: `{strategy, strategy_version, catalogue_sha256, basis}` (+ `declared_notes`, `traced_notes` for
  basis declared) on a generator directive.
- **Generator id text**: `strategy@version` on each occurrence a generator directive produced.
- **Declaration**: a `generated` entry of a write or replace request.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Planted write, replace and morph tests show the generator on 100% of declared or generated occurrences and
  on 0 occurrences of hand-edit, policy and input-policy directives.
- **SC-002**: The same requests without a declaration give traces byte-identical to before (checked by digest in the
  tests).
- **SC-003**: Every invalid declaration in the planted set (unknown, policy editor, non-generator op, disabled,
  out-of-range, duplicate, empty) is refused with nothing written.
- **SC-004**: MG-3691's provenance function labels the planted declared write trace gen171 and the undeclared one none.
- **SC-005**: No stored trace, review step or Music count changes: the feature adds fields to new traces only.

## Assumptions

- The declaration is the writer's claim, checked against the catalogue but not regenerated. `basis` keeps it apart from
  morph's own run; whether the review accepts declared spans for decision 171 is MG-3691's rule, not this feature's.
- MG-3691 (feat/mg-3691-gen171-provenance at ea5743f84) is not on proto yet; its reader is consumed through a test that reads the trace field names only (or runs its
  function from its branch when present). No reader change here.
- The guard rail holds: no acceptance, morph-batch, score-batch, census or re-prove number moves; old trace files are
  untouched.
