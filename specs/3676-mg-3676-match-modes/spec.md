# Feature Specification: Versioned event matcher mg.match/1 (identity, edit-2tick, hook-legacy-ppq8)

**Feature Branch**: `feat/mg-3676-match`

**Created**: 2026-12-17

**Status**: Draft

**Input**: User description: "MG-3676: every label, coverage receipt and trace names its matcher mode and version;
hook-legacy-ppq8 reproduces 0/97 on the eight hook maps (hookmaps/index.tsv sha256 723135700c2e...) byte for byte; a
three-note chord re-pitched in place leaves the ambiguous pairs explicit in identity and edit-2tick modes; the old and
new matchers run side by side on the registered steps and every changed verdict is listed before any replacement."
(Codex R9-19 and R9-44; eng-r8 section 2.4 fix 4. Predecessors MG-3649 edit trace and MG-3644 atomic bundles.)

## Context

Two note matchers decide today which note of one MIDI file is "the same note" in another, and nothing records which
one, or which version of it, produced a result:

- the **event pairing** (`midigenesis events pair` and its Python mirror in the review scripts): exact event ids first;
  then, among the notes left, unique matches only: same onset and pitch class (a register move), the one note at an
  onset (a pitch change), and the same pitch with the onset moved by 1 or 2 ticks. Anything else is left unresolved,
  but a tie is not told apart from a note with no counterpart. It feeds the decision-140 silent-key check, coverage
  receipts (gross changed notes), the chart review's paired counts, the decision-171 and 181 counts and the
  chart-write and chart-replace edit traces;
- the **hook matcher** (Music's hooksurv method, the review scripts' hook survival): per frozen hook occurrence, the first
  top-line note within plus or minus PPQ/8 ticks of each hook tick, exact or transposed.

If either rule changes, old and new results cannot be told apart, and a changed verdict would pass unnoticed.

## Clarifications

### Session 2026-12-17

Resolved with documented defaults (autonomous run; reversible lead-agent decisions):

- Q: What is a matcher's name? → A: A descriptor `mg.match/1` {mode, version, parameters}. Modes: `identity` (exact
  event ids only), `edit-2tick` (today's event pairing, tolerance 2) and `hook-legacy-ppq8` (today's hook matcher).
  Each starts at version 1, defined as today's behaviour, so naming a matcher changes no pair and no verdict.
- Q: What is "explicit" ambiguity? → A: After pairing, the notes left on both sides are grouped per track by onset
  (notes whose onsets lie within the mode's onset tolerance join one group; identity's tolerance is 0). Every group
  with notes on both sides is listed with every note id on each side; it is `ambiguous` when either side has more than
  one note, otherwise a one-to-one candidate. These notes stay unresolved: they are never paired, never counted as
  unchanged and never silently dropped; ambiguous notes are counted separately.
- Q: Which is "old" and which is "new" in the side-by-side run? → A: Old is edit-2tick version 1 (the rule every
  current verdict used); new is identity version 1. The comparison reports, never replaces: no default changes in this
  feature, and a later switch needs the comparison list and its own owner decision.
- Q: Which verdicts does the comparison cover? → A: The matcher-dependent numbers per step: paired, unresolved and
  ambiguous counts; gross changed notes (the coverage receipt count); decision-171 ambiguous notes; decision-140 newly
  silent, unknown and unresolved notes when a key map is given. Hook survival uses its own matcher, which neither
  event mode changes, so it is not compared. A step is listed when any of the numbers differs between the two modes.
- Q: Where do registered steps come from? → A: A steps file (tab-separated: step, final MIDI, parent MIDI and optional O
  MIDI and key map paths) that the operator writes; the product reads the files in place. The registered
  steps are Music's private data: the comparison on them is a local run whose summary (counts and hashes only) is
  recorded; tests use dev fixtures only.
- Q: Through which commands are the modes and the comparison used? → A: `midigenesis events pair A B [--match
  identity|edit-2tick]` (default edit-2tick); `midigenesis events hook MIDI --map MAP.json --o-sha256 HEX` for
  hook-legacy-ppq8; `midigenesis events compare STEPS.tsv` for the side-by-side run. All write JSON with `--json`.
- Q: What do the comparison's exit codes mean? → A: 0 when the steps file was read and every step was compared or
  listed as failed (changed steps are listed, not refused); 2 for a usage error or a malformed steps file; 3 when the
  steps file cannot be read. A changed step never fails the run: the list is the deliverable.
- Q: How do the review scripts name a matcher, given they use their own mirror of the pairing? → A: They name
  `edit-2tick` version 1 for the mirror and `hook-legacy-ppq8` version 1 for hook survival, from one shared descriptor
  constant; a parity test pins the mirror's pairs to the product's edit-2tick pairs on the planted fixtures.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every result names its matcher (Priority: P1)

A reviewer reads an edit trace, a coverage receipt, an event pairing, an acceptance verdict's silent, change-count or
hook section, or a chart review row. Each names the matcher that produced it: mode and version.

**Why this priority**: Without the name, a later rule change is invisible and results from two rules get mixed.

**Independent Test**: Run `events pair`, a chart write with its edit trace, a coverage receipt and an acceptance run on
dev fixtures; every one carries `matcher` with schema mg.match/1, a mode and version 1.

**Acceptance Scenarios**:

1. **Given** two MIDI files, **When** the event pairing runs, **Then** its result names `edit-2tick` version 1 by
   default, and the pairs are exactly today's pairs.
2. **Given** a chart-write or chart-replace result, **When** it carries mg.edit.trace/1, **Then** its `matcher` field
   is the mg.match/1 edit-2tick descriptor; a morph trace, which pairs by request index, keeps
   `{"schema": "mg.edit.pair/1", "mode": "index"}` (the name slot-7's MG-3649 amendment writes; not an event matcher).
3. **Given** a coverage receipt, a chart review row or an acceptance verdict, **When** it reports paired or changed
   notes, silent keys or hook survival, **Then** that section names its matcher.

---

### User Story 2 - Ambiguous pairs are explicit (Priority: P1)

A three-note chord is re-pitched in place. The reviewer sees which notes could match which, instead of three silently
unresolved notes.

**Why this priority**: An unlisted tie is read as "no counterpart" and changes silent-key and change counts.

**Independent Test**: A parent with a C-E-G chord at one onset and a child with D-F-A at the same onset: in identity
and edit-2tick modes the result lists one ambiguous group with the three parent ids and the three child ids, and none
of the six notes is paired.

**Acceptance Scenarios**:

1. **Given** the re-pitched chord, **When** either mode runs, **Then** the group is listed with both sides' ids and
   the notes are counted as ambiguous, not as unchanged or unmatched.
2. **Given** a single re-pitched note, **When** edit-2tick runs, **Then** it is paired (kind pitch) as today; in
   identity mode it stays unpaired and is listed as a one-to-one candidate group (not ambiguous).
3. **Given** a chord moved as a whole by 1 tick, **When** edit-2tick runs, **Then** it pairs as today (onset kind).

---

### User Story 3 - The legacy hook matcher reproduces the frozen result (Priority: P1)

The hook survival of the eight registered steps, run through the product's `hook-legacy-ppq8` mode, gives the same
rows and lost-occurrence lines as Music's frozen run: 0 of 97 occurrences surviving.

**Why this priority**: The hook label (decision 161) must not move when the matcher becomes named.

**Independent Test**: On a planted hook map and MIDI (dev fixture), the product and the review scripts' hook survival
give identical sections; locally, the eight steps' output equals the frozen surv8 rows byte for byte.

**Acceptance Scenarios**:

1. **Given** a hook map whose O MIDI hash differs, **When** survival runs, **Then** status is map_mismatch as today.
2. **Given** an occurrence found transposed, exact or lost, **When** survival runs, **Then** counts, lost lines (the
   first five) and the label equal the review scripts' result.

---

### User Story 4 - Old and new matchers side by side (Priority: P2)

Before any replacement, a reviewer runs both matchers over the registered steps and gets the list of every step whose
verdict numbers differ.

**Why this priority**: A replacement must be decided on a complete list, not discovered later.

**Independent Test**: A steps file of planted dev-fixture steps (one unchanged, one re-pitched chord, one single
re-pitch) lists exactly the steps whose numbers differ, with old and new values per field.

**Acceptance Scenarios**:

1. **Given** a steps file, **When** the comparison runs, **Then** every step gets a row with both modes' numbers and
   a `changed` list naming each differing field; a summary counts steps compared, changed and failed.
2. **Given** a step whose files are missing, **When** the comparison runs, **Then** that step is listed as failed with
   the reason and the run continues.

### Edge Cases

- A track only on one side: its notes are unresolved on that side and form no group.
- Duplicate notes (same track, onset and pitch): occurrence numbers keep their ids distinct, as today.
- A group spanning a chain of nearby onsets in edit-2tick (onsets 0, 2, 4): the onsets join through the tolerance
  into one group.
- A hook map with no occurrence or not mapped: the reason is kept, as today.
- An unknown mode or version requested: refused as a usage error; nothing runs.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The matcher descriptor `mg.match/1` MUST carry mode (`identity`, `edit-2tick`, `hook-legacy-ppq8`),
  version (1) and its parameters (onset tolerance in ticks for the event modes; the window as PPQ/8 for the hook mode).
- **FR-002**: `edit-2tick` version 1 MUST give exactly today's event pairs (ids, kinds, velocity and length flags) and
  unresolved notes; `identity` version 1 MUST pair only notes with equal event ids.
- **FR-003**: Both event modes MUST list ambiguous groups as defined in the Clarifications, with each side's note
  ids, the track and the onset span; ambiguous notes remain unresolved and are counted separately.
- **FR-004**: `hook-legacy-ppq8` version 1 MUST give the same hook survival section as the review scripts' hook
  survival (status, occurrences, exact, transposed, lost, the first five lost lines, survival and label).
- **FR-005**: `midigenesis events pair` MUST accept `--match identity|edit-2tick` (default edit-2tick) and report
  `matcher` and the ambiguous groups; `midigenesis events hook` MUST run hook-legacy-ppq8 on one MIDI and hook map; an
  unknown mode or a missing argument is a usage error (exit 2) and nothing runs.
- **FR-006**: mg.edit.trace/1's top-level `matcher` field (added by the MG-3649 amendment as
  `{"schema": "mg.edit.pair/1", "mode": "events-pair"}` for chart-write and chart-replace) MUST become the mg.match/1
  edit-2tick descriptor; chart-morph keeps `{"schema": "mg.edit.pair/1", "mode": "index"}`. Coverage receipts copy the
  trace's object.
- **FR-007**: The review tools' results that depend on matching (coverage receipts, chart review rows, the acceptance
  verdict's silent, change-count and hook sections) MUST name their matcher; their numbers MUST NOT change.
- **FR-008**: A comparison command MUST run edit-2tick version 1 and identity version 1 side by side over a steps
  file (`midigenesis events compare`) and list, per step, both modes' verdict numbers (Clarifications) and every
  differing field, plus a summary; it replaces nothing; exit codes as in the Clarifications.
- **FR-009**: The matcher and comparison code MUST stay in the Qt-free core, be deterministic (same input, same
  bytes) and make no network connection.
- **FR-010**: Tests MUST cover User Stories 1-4 on dev fixtures only; the eight-step hook reproduction and the
  registered-step comparison are local runs whose summaries (counts and hashes only) are recorded in the spec folder.

### Key Entities

- **Matcher descriptor (mg.match/1)**: mode, version, parameters.
- **Ambiguous group**: track, onset span, the note ids on each side.
- **Step row**: step id, the files' hashes, per-mode verdict numbers, the changed fields.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the matching-dependent results named in FR-005..FR-007 carry a matcher descriptor.
- **SC-002**: On the planted fixtures, edit-2tick version 1 pairs equal the review scripts' pairing in 100% of cases,
  and the re-pitched three-note chord yields one ambiguous group of 3 and 3 notes in both event modes.
- **SC-003**: On the eight registered hook steps, the product's hook-legacy-ppq8 rows equal the frozen run byte for
  byte: 97 occurrences, 0 surviving.
- **SC-004**: The comparison lists every planted step whose numbers differ and no other; on the registered steps it
  completes and records how many steps changed.
- **SC-005**: Existing acceptance, coverage and chart review tests give the same numbers as before (matcher names
  added only).

## Assumptions

- Version 1 of each mode is today's behaviour; any change to a rule later is a new version, not an edit of version 1.
- The hook maps, surv8 output and registered steps are Music's private data under MidiGenesis-tmp; they are read in
  place locally and never committed.
- The review scripts' Python pairing stays as the mirror of edit-2tick version 1 (the parity oracle) in this feature.
- Out of scope: switching any default matcher, changing any verdict rule, the export occurrence sidecar (MG-3677).
