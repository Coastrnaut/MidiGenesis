# Feature Specification: Review checks generator-171 provenance from the edit trace

**Feature Branch**: `feat/mg-3691-gen171-provenance`

**Created**: 2026-12-18

**Status**: Draft

**Input**: User description: "MG-3691: accept.py derives the decision-171 category from the MG-3649 edit trace
(generator id; no later tool changed pitch or duration of those notes) instead of trusting the --gen171 registration;
a step whose trace shows a later pitch or duration edit is labelled gen171+post-edit and keeps the attack-count rule;
a missing or unreadable trace refuses the gen171 label; planted tests for pure generator output, re-pitched and
shortened cases; the rule hash moves and is listed as a new rule version." (Research proposal 12-18 after the
163-s008 diagnosis, f-programme/diag-163-s008.md; lead allocation under decision 231. Predecessors MG-3640, MG-3644,
MG-3649.)

## Context

Owner decision 171 lets the catalogue generators add and remove notes: for generator output the "no note added or
removed" rule (the attack-count rule) does not apply, and every other guard still does. Today the acceptance step does
not check where the notes came from. It allows any change in note count, and the step's generator status rests only on
Music's own registration flag (`--gen171` in Music's step register). In 163-s008 the onsets came from a generator, but
every pitch was then re-walked by another tool and 20 hook notes were shortened from 462 to 200 ticks, and the step
still passed as generator output.

The chart tools already write an edit trace (`mg.edit.trace/1`, MG-3649) for every chart edit: which directive (the
generator strategy, an explicit change, a write or a replace) produced which note occurrence, with the before and after
note and the changed fields. This feature makes the acceptance step read those traces and decide the generator label
itself.

The scope of decision 171 for post-edited generator output waits for an owner ruling, so that choice is a switch with
a conservative default.

## Clarifications

### Session 2026-12-18

Resolved with documented defaults (autonomous run; reversible lead-agent decisions):

- Q: Where do the traces come from? → A: The acceptance contract names them, each with its path and sha256 like every
  other input (`traces`: a list of `{path, sha256}`, oldest edit first). A trace file holds one trace, a list of traces,
  or a chart-tool result that carries `edit_trace` (chart-morph, chart-write) or `scopes[].edit_trace` (chart-replace).
  Without `traces` in the contract, `--trace FILE` (the edit trace already given for the binding) is read the same way.
- Q: When do traces "join" the step? → A: Each trace names the sha256 of the chart source before and after its edit.
  Traces with the same before and after belong to one edit (one per lane and section). The edits must form a path
  from the parent's chart source (its contract sha256) to the final's, each edit starting where the previous one ended.
  A trace off that path, or a path that does not reach the final, refuses the label.
- Q: What is a generator directive? → A: A directive whose op names a catalogue generator strategy: any op other than
  the non-generator ops `write`, `replace`, `changes`, `policy` and `input_policy`. Its op is recorded as the generator
  id.
- Q: What are generator notes? → A: The `after` note of every added, changed or trimmed occurrence of a generator
  directive, identified by lane, section, onset, duration and pitch. A note a later directive changes is followed to
  its new values.
- Q: What is a post edit? → A: An occurrence of a later non-generator directive whose `before` note is a generator note
  and that changes its pitch or duration or removes it. A later generator directive is generator output itself, not a
  post edit. Changes to onset or velocity only are not post edits. "Later" means a later edit on the path. Inside one
  trace the order of a generator directive and a non-generator directive is not visible (one morph may carry a strategy
  and explicit changes), so every pitch or duration change or removal by a non-generator directive in a trace that also
  has a generator directive counts as a post edit (conservative).
- Q: Which counts does the attack-count rule compare? → A: The final against its immediate parent, per lane (the
  step's own edit, which the traces cover). Counts against O are reported, never blocking. Earlier steps were judged
  when they were made, and a chain of generator steps would otherwise refuse every later edit.
- Q: Does a missing trace refuse the whole verdict? → A: No. A missing, unreadable, hash-mismatched or non-joining
  trace refuses only the gen171 label (label `refused`, with the reason). The attack-count rule then applies; a step
  whose note counts are unchanged still passes it.
- Q: What does the post-edit switch do? → A: `--post-edit-policy keep-attack-count` (default) keeps the attack-count rule
  for a gen171+post-edit step. `--post-edit-policy allow` treats it like pure gen171 output. Either way the label stays
  gen171+post-edit and every post edit is listed.
- Q: Is the label part of the rules stamp? → A: No. The stamp is unchanged so that existing credit checks keep reading
  it. The rule version is named by the verdict's rule hashes: a new rule `gen171_3691`, plus the moved 128-142 hash, a
  new row "MG-3691" in the reprover's version table.
- Q: Does the MG-3641 batch use it? → A: Yes. The batch calls the same verdict code. A batch candidate carries no
  trace, so its label is `refused`, and a count change makes it inconclusive unless the batch input names traces per
  candidate (the same `traces` field).

### Session 2026-12-18 (checklist review)

- Q: Does the exemption cover every lane of a gen171 step? → A: No, only generator lanes. A lane is exempt from the
  attack-count rule only when a generator directive edited it and every note added to or removed from it by a
  non-generator directive is a post edit (which the policy then decides). A count change on any other lane keeps the
  attack-count rule, whatever the step's label.
- Q: What is a "lane" here? → A: The trace's lane code (for example `BASS`), mapped to the MIDI track name that the
  verdict's attack counts use (for example `08 Electric bass, finger and slap`) by the reader it already runs: the
  chart-extract command of the same midigenesis program on the final chart source, for that lane and section, gives
  the track. One start per distinct lane and section. A lane the reader cannot extract refuses the label ("trace lane
  <code> section <n> names no track").

### Session 2026-12-18 (clarify)

- Q: If the contract names traces and `--trace` is also given, which is read? → A: The contract's traces. `--trace` is
  read only when the contract has no `traces` field. The verdict records which source it used.
- Q: What if the parent and the final have the same chart source? → A: The path must contain at least one edit. If no
  edit joins them, the label is `refused` ("no edit between the parent and the final source"), and an unchanged source
  cannot change note counts anyway.

### Session 2026-12-18 (research review; lead decision, pre-gate)

Research reviewed the rule and the side-by-side (f-programme/mg3691-side-by-side.md). The lead applied its conditions
before the gate, as spec work under research's review:

- Q: Which steps does the rule block? → A: Going forward only. The attack-count cause blocks for a step registered after
  `MG3691_SINCE` (2026-12-18T06:00:00Z, read from Music's step.json `utc` beside the final MIDI, matched by MIDI hash and
  step id) and for a step not registered yet (a new candidate, or a missing, unreadable or malformed record:
  conservative). A step registered at or before the cut keeps its verdict and stamp. The cause becomes a report-only note
  in `gen171.would_be` ("would be inconclusive under MG-3691: ..."). `gen171.scope` reports applies, registered_utc,
  since and note. The cut is a rule constant (rule_constants), so moving it changes the reproof constants.
- Q: How are ancestors reported? → A: `gen171.ancestors` lists each chain step, then the parent when it is not O, with the
  rule version it was judged under (from its registration time: after the cut `MG-3691`, else `earlier`). An earlier
  ancestor carries the note "ancestor unverified under MG-3691". Ancestors are reported only and never re-judged.
- Q: Is chart-morph `input_policy` silence decision-171 output? → A: No. `silence` is one of chart-morph's 21 policy
  editors (`chart-morph --catalog` → `policy_editors`), not one of its 293 catalogue strategies, and its trace op is
  `input_policy`, which the rule lists as a non-generator op. Notes it removes are not decision-171 output.
- Q: The post-edit default? → A: Unchanged: `keep-attack-count` (refusing). `allow` stays opt-in.
- Known limit (follow-up id from the lead): chart-write and chart-replace record `write` or `replace`, not the generator
  id, in the MG-3649 trace. No code here.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Pure generator output keeps the decision-171 allowance (Priority: P1)

Music runs a catalogue generator on one lane, which adds and removes notes, and proposes the result. The acceptance step
reads the step's edit trace, finds the generator directive, sees that no later tool re-pitched, shortened or removed
those notes, labels the step `gen171` and does not apply the attack-count rule. Every other guard still applies.

**Why this priority**: This is decision 171's allowance, which the step must keep for real generator output.

**Independent Test**: A planted chart edit by a generator strategy on the dev fixture, with its trace, gets label
`gen171` and no attack-count cause.

**Acceptance Scenarios**:

1. **Given** a step whose single edit is a generator directive that changed a lane's note count, **When** it is
   accepted with its trace, **Then** the label is `gen171`, the generator id is recorded, and no attack-count cause
   appears.
2. **Given** the same step, **When** the attack counts against O also differ, **Then** they are reported and never
   block.

---

### User Story 2 - Post-edited generator output keeps the attack-count rule (Priority: P1)

After generation, another tool re-pitches or shortens some of the generated notes (as in 163-s008). The trace shows the
later edit. The step is labelled `gen171+post-edit`, each post edit is listed, and under the default policy the
attack-count rule applies: a changed note count makes the verdict inconclusive.

**Why this priority**: This is the gap the 163-s008 diagnosis found.

**Independent Test**: Planted re-pitched and shortened cases on the dev fixture.

**Acceptance Scenarios**:

1. **Given** generator output followed by an explicit change of one generated note's pitch, **When** it is accepted
   with both traces, **Then** the label is `gen171+post-edit`, the post edit lists the lane, section, note and changed
   field `pitch`, and the verdict is inconclusive with the attack-count cause.
2. **Given** the same step shortened instead (field `duration`), **Then** the same holds.
3. **Given** the re-pitched step and `--post-edit-policy allow`, **Then** the label is unchanged, the post edits are
   still listed, and no attack-count cause appears.
4. **Given** generator output followed by a velocity-only change, **Then** the label is `gen171` (velocity is not a
   post edit).

---

### User Story 3 - No trace, no label (Priority: P1)

A step arrives with no trace, an unreadable one, one whose sha256 differs from the contract, or one that does not join
the parent's chart source to the final's. The acceptance step refuses the gen171 label, says why, and applies the
attack-count rule.

**Why this priority**: The label must never rest on registration alone.

**Independent Test**: The same generator step with its trace left out, its hash changed, or a trace of another edit.

**Acceptance Scenarios**:

1. **Given** no trace, **Then** the label is `refused` ("no edit trace"), and a changed note count is an inconclusive
   cause.
2. **Given** a trace whose sha256 differs from the contract, or an unreadable file, **Then** the label is `refused` with
   that reason. The verdict is not an error.
3. **Given** a trace of a different edit (its source hashes do not lead from the parent to the final), **Then** the
   label is `refused` ("the traces do not join the parent to the final").
4. **Given** a step with unchanged note counts and no trace, **Then** no attack-count cause appears.

---

### User Story 4 - Versioned rule (Priority: P2)

Every verdict records the rule that decided the label. Old verdicts keep their stamps and rule versions, and the
reprover names the new version.

**Independent Test**: The rule hashes carry `gen171_3691`, and the reprover maps the new 128-142 hash to "MG-3691".

**Acceptance Scenarios**:

1. **Given** any verdict, **Then** its rule hashes list `gen171_3691` with its source hash, enabled and blocking.
2. **Given** a verdict made under the new code, **When** the reprover reads it, **Then** its version is "MG-3691",
   and a verdict made under MG-3628 is still "MG-3628".

### Edge Cases

- A trace with no generator directive (only explicit changes or a write): label `none`, and the attack-count rule
  applies.
- A gen171 step whose count also changed on a lane no generator touched: that lane keeps the attack-count rule.
- One morph with a strategy and explicit changes: the explicit pitch or duration changes count as post edits.
- Two generator directives in a row: the second one's output is generator output, and no post edit is recorded.
- A generator note removed by a later explicit change: a post edit (kind removed).
- A trace from chart-replace (a list of scopes): every scope's trace counts as part of one edit.
- A step whose parent and final have the same chart source: no edit joins them, so the label is `refused` (see
  Clarifications).
- A chart-tool result file without any trace in it: unreadable for this purpose, so the label is `refused`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The acceptance step MUST decide the decision-171 label of a step only from the step's edit traces, never
  from a registration flag.
- **FR-002**: Traces MUST be pinned: named in the contract with path and sha256 (or, only when the contract names none,
  given with `--trace`). A missing,
  unreadable or mismatched trace MUST refuse the label with its reason and MUST NOT turn the verdict into an error.
- **FR-003**: The traces MUST join the parent's chart source to the final's by their before and after hashes.
  Otherwise the label MUST be refused.
- **FR-004**: A directive whose op is not one of `write`, `replace`, `changes`, `policy` and `input_policy` MUST count as
  a generator, and its op MUST be recorded as the generator id.
- **FR-005**: A later non-generator directive that changes the pitch or duration of a generator note, or removes it,
  MUST be recorded as a post edit (lane, section, note before and after, fields, op). Onset- and velocity-only changes
  MUST NOT count.
- **FR-006**: The label MUST be `gen171` (generator directive, no post edit), `gen171+post-edit` (generator directive and
  at least one post edit), `none` (traces join but no generator directive) or `refused`.
- **FR-007**: The attack-count rule MUST make the verdict inconclusive when a lane's note count differs from the
  parent's. A lane is exempt only when the label is `gen171` (or `gen171+post-edit` with the post-edit policy `allow`)
  and the lane is a generator lane (see Clarifications). The cause MUST name the lanes and the label.
- **FR-008**: The post-edit policy MUST be a switch with values `keep-attack-count` (default) and `allow`, recorded in
  the verdict.
- **FR-009**: Note-count differences against O MUST be reported and never block.
- **FR-010**: Every verdict MUST carry a `gen171` section: label, reason, generator ids, post edits (at most 20 listed,
  with their total), the trace hashes read, and the policy.
- **FR-011**: The rule hashes MUST include a new rule `gen171_3691` (enabled, blocking). The reprover's version table
  MUST gain a row "MG-3691" for the new 128-142 and chain_revoked hashes. Earlier rows and stamps stay.
- **FR-012**: The rules stamp MUST NOT change.
- **FR-013**: The batch path (MG-3641) MUST use the same rule, reading `traces` per candidate when given.
- **FR-015**: The attack-count cause MUST block only for a step registered after `MG3691_SINCE` or not registered; an
  earlier registered step MUST keep its verdict and get the report-only `gen171.would_be` note (research review).
- **FR-016**: Every verdict MUST report `gen171.ancestors`: each chain step and a parent other than O, with the rule
  version it was judged under; an earlier one is noted "ancestor unverified under MG-3691" and never re-judged.
- **FR-014**: The feature MUST stay offline, start no program other than the midigenesis reader it already runs, and
  leave the Qt-free core unchanged.

### Key Entities

- **Edit trace** (`mg.edit.trace/1`, MG-3649): one lane and section of one chart edit. Holds the before and after
  source hashes, the directives (op), and the occurrences (kind, directive, before and after note, changed fields).
- **Generator note**: a note produced by a generator directive, followed through later edits.
- **Post edit**: a later non-generator change to a generator note's pitch or duration, or its removal.
- **gen171 section**: the label record in the verdict.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The planted pure-generator step is labelled `gen171` with no attack-count cause.
- **SC-002**: The planted re-pitched and shortened steps are labelled `gen171+post-edit`, list each post edit, and are
  inconclusive under the default policy and not under `allow`.
- **SC-003**: The no-trace, mismatched-hash and non-joining cases are labelled `refused` with their reason, and none is
  an error verdict.
- **SC-004**: The verdict's rule hashes name `gen171_3691`, and the reprover names the new version "MG-3691".
- **SC-005**: The existing acceptance tests pass. Where an existing test relied on counts changing without a trace, it
  states the new expectation.

## Assumptions

- Chart tools write traces for morph, write and replace (MG-3649). Music keeps them beside each step (its trace files
  are already bound by `--trace` under MG-3652).
- `generate --fit-parent` output enters a chart through a chart tool whose trace names the generator strategy. A
  generator output that enters through `chart-write` (op `write`) is not recognisable as generator output. Such a step
  is labelled `none` until the chart tools record the generator id for written output. This is recorded as a known
  limit, not solved here.
- The owner's ruling on 171's scope may later change the default policy. That is a one-line default change plus a new
  rule version.
