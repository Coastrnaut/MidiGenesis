# Feature Specification: Common arm evidence envelope, noise controls and study-status refusal (MG-3679)

**Feature Branch**: `feat/mg-3679-arm-envelope`

**Created**: 2026-12-17

**Status**: Draft

**Input**: User description: "MG-3651 and MG-3656 write one envelope per arm: research's nine label fields (dialect,
route, model id, CLI version, effort, flags, format version, judge version, brief-pool hash), intended-cell manifest, O
or parent and output hashes, scope, parameters, builds made and scored, controls, coverage, verdict and reasons, treatment
type gen, morph or conformance; arms of two treatment types are never pooled; a study purpose without protocol_sha256 and
a pin-lock record hash is refused; declared controls (3 unchanged and 3 same-seed per deterministic fixture and build;
optional descriptive repeats for generation) are recorded as controls, never as attempts, and any disagreement is
flagged; refusals, aliases and omissions reconcile to the intended cells. Lead: the study check refuses hand edits and
overrides." Sources: the round 9 steering answers R9-10, R9-11 and R9-12 (STEER.md on steer/codex).

## Meaning of "arm" (mapping)

Two arm drivers exist. The **experiment arm** (MG-3651, `midigenesis experiment arm`) puts a list of items through one
morph plan template: its treatment is `morph`. The **factory run** (MG-3656, `factory plan|run`) sends one Create
request per cell on one factory arm label: its treatment is `gen`, or `conformance` when its purpose is conformance. Each
run folder of either driver is one arm, and each writes the same envelope. Research reads arms only through envelopes.

## Clarifications

### Session 2026-12-17

Autonomous run: each question was resolved with the recommended default (a reversible lead decision under the standing
rule) and recorded here.

- Q: When is the envelope written, given that both drivers resume? → A: At the end of every invocation of the driver
  (done, stopped, paused or incomplete), replacing the previous envelope in one atomic step. It always describes the
  arm's state at that moment, and its `state` says whether every intended cell has an outcome (`complete`) or not
  (`open`). Hand edits are caught by the envelope's own hash, not by forbidding a rewrite.
- Q: Which label values may be empty? → A: All nine keys must be present. `effort`, `flags` and `cli_version` may be the
  empty string when the route has none (the API and mock routes have no CLI; effort may be unset). `judge_version` is
  `none` when no judge scored the arm. `brief_pool_sha256` is the pool file's sha256 for a factory run and the
  declaration's fingerprint for an experiment arm. `dialect` is `funk`, `industrial` or `mixed`; `unknown` is allowed
  only outside study purposes.
- Q: What does a study arm need, and who supplies it? → A: The purpose `study` needs `protocol_sha256` (the committed
  protocol file's sha256) and `pin_lock_sha256` (the hash of the signed pin-lock record that research certifies). Both
  are 64 lower-case hex characters, given at plan time and pinned with the plan. Without them the plan is refused and
  nothing runs. Any other purpose is recorded as `study_eligible: false`.
- Q: How are the 3 + 3 controls run? → A: The arm declares them; the driver runs them as controls, separate from the
  intended cells, and the envelope records them under `controls`, never as attempts. For the experiment arm, a
  declaration names an `unchanged` control item (a plan that should leave the fixture as it is) and a `same_seed` control
  item (a plan repeated with the same seed), each run a declared number of times (default 3). All repeats of one control
  on one fixture and build must give the same output hash; any difference is a disagreement. For generation (the factory
  run), repeats are optional and descriptive only: they are listed, never required and never compared as a noise floor.
- Q: Does a disagreement or a missing control change the verdict? → A: A disagreement is flagged
  (`controls.disagreement` in the reasons, and the envelope check reports it), and a deterministic arm with fewer than
  3 + 3 controls per fixture and build has the reason `controls.incomplete`. Neither changes any score; both make the arm
  unfit for a study verdict (`study_eligible: false`).
- Q: What is an "override"? → A: Any field the schema does not name, including any key named `override` or `overrides`
  at any level, and any envelope whose recorded hash does not match its content. The check refuses all of these.
- Q: How do refusals, aliases and omissions reconcile? → A: Every intended cell has exactly one outcome: `delivered`,
  `refused` (with a code), `failed` (with a code), `alias` (naming the cell whose output it shares), `omitted` (with a
  reason) or `pending`. An outcome for a cell that was not intended is refused, and so is a cell with two outcomes.
- Q: Does the factory run take generation repeats in this feature? → A: They are optional (R9-11: descriptive only). The
  factory run records none by default and its envelope's `controls` is empty with no `controls.*` reason; the envelope
  accepts `repeat` controls from a driver that runs them, and the check never requires them for `gen`.
- Q: What is an experiment item's output hash? → A: The sha256 of the item's verified MIDI files, sorted by name and
  joined as `name sha256` lines; an item with no verified file has no output hash and its outcome is `delivered` with an
  empty output list only when its run finished, else `failed`. A control's output hash is computed the same way.
- Q: How does the Python arm driver write its envelope without envelope logic in Python? → A: It writes the facts it
  holds (label inputs, cells, outcomes, controls) as a draft and runs `midigenesis envelope write --draft FILE --dir
  ARM_DIR`, which completes, checks, hashes and writes the envelope; a refused draft makes the arm command exit 2.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One envelope per arm from both drivers (Priority: P1)

A researcher reads the evidence of an arm (a factory run or an experiment arm) without knowing which driver made it. At
the end of each run the driver writes `envelope.json` into the arm's folder: the nine label fields, the treatment type,
the intended cells and the outcome of each, the parent and output hashes, scope, parameters, the builds that made and
scored the items, controls, coverage, the verdict and its reasons.

**Why this priority**: Research's arms are read only through envelopes (R9-10); without one, no arm can be reported.

**Independent Test**: Run a four-cell factory run on the mock route and a two-item experiment arm on the funk-002 dev
fixture; each folder holds one envelope that passes the check and lists every intended cell once.

**Acceptance Scenarios**:

1. **Given** a finished factory run of 4 cells, **When** the envelope is checked, **Then** it passes, has the nine label
   fields, treatment `gen`, 4 intended cells with one outcome each and an output hash for each delivered cell.
2. **Given** a two-item experiment arm, **When** it ends, **Then** its envelope has treatment `morph`, the parent hash of
   each item and the output hashes of its run.
3. **Given** a factory run paused after 2 of 4 cells, **When** the envelope is read, **Then** its state is `open` and the
   other 2 cells are `pending`.

### User Story 2 - Study status is refused without a protocol and pin lock (Priority: P1)

A study arm can only start with a committed protocol and a signed pin lock (R9-12). An arm whose envelope was edited by
hand or carries overrides is refused by the study check.

**Why this priority**: Study evidence must be traceable to its protocol and must not be changed after the run.

**Independent Test**: Plan a factory run with purpose `study` and no hashes (refused, nothing written); with both hashes
(planned). Edit one byte of an envelope and add an `override` key to another: the check refuses both.

**Acceptance Scenarios**:

1. **Given** purpose `study` without `protocol_sha256` or `pin_lock_sha256`, **When** the run is planned, **Then** it is
   refused with `study.unpinned` and nothing is sent or written.
2. **Given** an envelope whose content no longer matches its hash, **When** it is checked, **Then** it is refused with
   `envelope.edited`.
3. **Given** an envelope with an unknown key or an `override` key, **When** it is checked, **Then** it is refused with
   `envelope.override`.

### User Story 3 - Controls and pooling (Priority: P2)

Declared controls are recorded as controls and compared; arms of two treatment types are never pooled (R9-11, R9-10).

**Why this priority**: Controls are a drift alarm; pooling gen with morph would mix different treatments.

**Independent Test**: An experiment arm declaring 3 unchanged and 3 same-seed controls records 6 controls, none counted
as an attempt; a planted control whose output differs is flagged. Pooling a gen envelope with a morph envelope is
refused.

**Acceptance Scenarios**:

1. **Given** 3 unchanged and 3 same-seed controls that agree, **When** the envelope is checked, **Then** it passes with
   6 controls and no `controls.*` reason, and the intended cells' attempts are unchanged.
2. **Given** one same-seed repeat with a different output hash, **When** checked, **Then** the reasons include
   `controls.disagreement` and `study_eligible` is false.
3. **Given** a morph envelope and a gen envelope, **When** they are pooled, **Then** the pool is refused with
   `envelope.treatment_mixed`.

### Edge Cases

- Two envelopes of the same treatment but different labels are refused when pooled (`envelope.label_mixed`).
- A deterministic arm with only 2 unchanged controls gets `controls.incomplete`.
- An outcome for a cell not in the manifest, or two outcomes for one cell, is refused (`envelope.reconcile`).
- An `alias` outcome naming a cell that is not delivered is refused (`envelope.reconcile`).
- A study envelope whose dialect is `unknown` is refused by the study check (`study.label`).
- A factory run on a brief pool (MG-3653) takes its dialect from the pool's profile; a cell list without one is
  `unknown`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Each arm folder MUST hold one envelope (`envelope.json`, schema `mg.arm.envelope/1`) written by the driver
  at the end of every invocation, atomically.
- **FR-002**: The envelope MUST hold the nine label fields: dialect, route, model id, CLI version, effort, flags, format
  version, judge version and brief-pool hash (rules for empty values in Clarifications).
- **FR-003**: The envelope MUST hold the treatment type (`gen`, `morph` or `conformance`), the purpose, the intended-cell
  manifest (cell, title, parent hash when there is one), one outcome per intended cell, the output hashes of delivered
  cells, the scope, the parameters, the builds that made and scored the items (build id and binary sha256), the
  controls, the coverage (state and receipt hash), the verdict and its reasons.
- **FR-004**: An envelope check MUST refuse a missing or malformed field (`envelope.schema`), an unknown field or an
  `override`/`overrides` key (`envelope.override`), a content hash mismatch (`envelope.edited`) and outcomes that do not
  reconcile to the intended cells (`envelope.reconcile`).
- **FR-005**: Pooling envelopes MUST refuse two treatment types (`envelope.treatment_mixed`) and two labels
  (`envelope.label_mixed`).
- **FR-006**: The purpose `study` MUST be refused at plan time without `protocol_sha256` and `pin_lock_sha256`
  (`study.unpinned`); both are pinned and recorded in the envelope. Other purposes record `study_eligible: false`.
- **FR-007**: The study check MUST, in addition to FR-004, refuse an envelope whose purpose is not `study`
  (`study.purpose`), whose hashes are missing (`study.unpinned`), whose dialect is `unknown` (`study.label`), or which
  carries `controls.disagreement` or `controls.incomplete` (`study.controls`).
- **FR-008**: Declared controls MUST be recorded under `controls` (kind, fixture, build, repeat, output hash), never as
  attempts of an intended cell. Repeats of one control kind on one fixture and build that differ MUST be flagged
  (`controls.disagreement`). A deterministic arm (morph, conformance) with fewer than 3 unchanged and 3 same-seed
  controls per fixture and build MUST get `controls.incomplete`. Generation repeats are descriptive only.
- **FR-009**: The experiment arm (MG-3651) and the factory run (MG-3656) MUST both write the envelope through the same
  envelope code (the experiment arm through `midigenesis envelope write --draft`), and the envelope MUST be checkable
  by one command (`midigenesis envelope check`, with `--study` for the study check, and `midigenesis envelope pool` for
  pooling).
- **FR-011**: The envelope MUST hold hashes, codes, counts and the facts listed above only: no prompt or reply text, no
  credentials, no absolute paths and no user names. Cell parent hashes of the experiment arm are the item plan's
  `reference.source.sha256` (the parent chart, as the experiment pins it); its dialect is the plan's
  `reference.dialect`.
- **FR-012**: Writing an envelope MUST NOT change any driver's scores, verdicts, records or sends, and MUST start no
  send of its own (no resend).
- **FR-010**: Tests MUST use dev fixtures, the scripted mock route and planted envelopes only; nothing reaches a model.

### Key Entities

- **Envelope**: one arm's evidence: label, treatment, purpose and study hashes, manifest, outcomes, hashes, scope,
  parameters, builds, controls, coverage, verdict, reasons, state, own hash.
- **Label**: the nine fields; two arms pool only with equal labels and equal treatments.
- **Outcome**: per intended cell: delivered, refused, failed, alias, omitted or pending, with code, reason and hashes.
- **Control**: kind (unchanged, same_seed, repeat), fixture, build, repeat number, output hash.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Both drivers' test arms produce an envelope that passes the check, with every intended cell listed exactly
  once.
- **SC-002**: A study plan without its two hashes is refused with 0 sends and no run folder content.
- **SC-003**: 100% of planted faults (edited byte, override key, unknown cell outcome, double outcome, mixed treatment,
  mixed label, control disagreement, missing controls) are refused or flagged with their named code.
- **SC-004**: Controls never change the count of attempts of an intended cell (0 extra attempts in the tests).

## Assumptions

- The envelope describes the arm; it does not score songs. Verdicts come from the drivers' own results (the factory's
  completion target, the experiment arm's receipt state).
- The pin-lock record itself (its content and signature) is research's; this feature only requires and records its hash.
- The build id is the product version string plus the git revision the binary was built from when known, and the binary
  sha256 is of the running program.
- MG-3651's driver stays a short Python script that hands the envelope's fields to the product command; the envelope
  logic is C++ (owner amendment 2026-12-06).
