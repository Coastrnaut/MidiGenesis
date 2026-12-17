# Feature Specification: Must-sound guards in the Qt-free core with a versioned kit keymap (MG-3678)

**Feature Branch**: `feat/mg-3678-core-must-sound`

**Created**: 2026-12-17

**Status**: Draft

**Input**: User description: "MG-3678 Must-sound guards in the Qt-free core with a versioned kit keymap (Codex 9c,
R9-39). silent_new, unknown_new and the decision 140/141 length check run in the product core and give the same
verdicts as the Python guards on planted fixtures and on the 8 credited steps; mg.kit.keymap/1 comes from the render
setup with its hash in every verdict; analyze reports, accept enforces; a missing keymap gives sound: pending, never a
pass; the factory record carries sound with the keymap hash. The acceptance script calls the product through a studio
command and keeps the Python as the parity oracle until it matches." Predecessors: MG-3608 (audibility receipts) and
MG-3657 (factory post-step). The occurrence receipt key stays with MG-3639.

## Background

Owner decision 140 (must sound) says a note moved onto a key or range the kit does not sound needs an audibility
receipt, or the title is not strict. Decision 141 says a candidate note may be at most 1 tick shorter than the shortest
note on its lane in O; a shorter one needs a gate receipt, or the title is pending. Today both rules exist only as Python
in the experiment review scripts (`silent_new`, `length_check`, `read_keymap`, `key_state`). The song factory, the
studio and every product caller cannot run them, and nothing in the product proves which kit keymap a verdict used.
This feature moves the three guards into the product's Qt-free core, behind one command, with the keymap's hash in every
result, and keeps the Python as an independent oracle that must agree.

## Clarifications

### Session 2026-12-17

Autonomous run: each question was resolved with the recommended default (reversible lead decision under the standing
rule) and recorded here.

- Q: Which command carries the guards? → A: `studio sound check` in the studio core program, beside MG-3608's
  `studio audibility` commands. It reads files only, writes nothing and never contacts a provider.
- Q: What does "analyze reports, accept enforces" mean for the command? → A: The command always reports (exit 0 with a
  verdict object, including when guards fail); `--enforce` makes a failing or pending sound verdict exit 7 (refused).
  accept.py decides the title's verdict from the reported codes, as it does today.
- Q: How does accept.py use the product result while the Python stays the oracle? → A: accept.py runs both on the same
  inputs (and the same proven receipt cells) and compares the parity fields. When they agree the product result is the
  one written; when they differ the verdict is `inconclusive` with the cause `sound parity mismatch` and both results
  are kept in the record. A missing product program is the same as a mismatch, never a silent Python-only pass.
- Q: Which fields must match for parity? → A: silent_new, unknown_new, unresolved_new, blocking_total, codes, the
  per-lane counts (lanes, unknown_lanes, unresolved_lanes), the counted cells, and for lengths below, exempt_one_tick,
  codes, the per-lane rows and cells; plus the keymap hash. Free text (rule wording, pairing description) is not compared.
- Q: How is the keymap hash computed? → A: sha256 of the keymap's canonical JSON (sorted keys, no spaces, non-ASCII
  escaped), the same bytes the review scripts' `fingerprint` hashes, so the product and the oracle name the same hash.
- Q: Where does the factory record get a keymap? → A: from a `--keymap FILE` (the render setup's mg.kit.keymap/1) on the
  post-step. A song has no parent, so its sound check is absolute: every note's own key state (silent or unknown notes
  are counted, no pairing). Without a keymap the record says `sound: pending (no keymap)`, never a pass, and the song is
  held with the reason `factory.sound_pending` only when `--require-sound` is given (default: recorded, not held), so
  existing factory runs without a keymap keep working.
- Q: What are the 8 credited steps? → A: accept.py's GRANDFATHERED list (057-s005, 075-s003, 076-s008, 103-s006,
  133-s018, 137-s025, 148-s006, 169-s004). Their files are Music's private data: the parity run on them is a local check
  whose summary (counts and hashes only) is recorded in this spec folder; the committed tests use dev fixtures only.
- Q: In the absolute check (no parent, used by the factory), how is a lane the keymap does not list treated? → A: Its
  notes are unknown (there is no O to say which keys the lane already plays), so the status is `pending` with the code
  `needs_probe`, never `pass`; a listed lane is matched by exact track name, else by a lane name that is a whole word of
  the track name (case ignored), as in the Python guard.
- Q: Does accept.py stop calling the Python once parity holds? → A: No, not in this feature: both run on every call
  until a later change removes the Python; the cost is one extra parse of the files (well under a second on a song).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The product decides whether a step's notes still sound (Priority: P1)

A reviewer (or the acceptance script) has a candidate MIDI file, its real parent, O and the kit keymap of the render
setup. They run one product command and get the decision-140 counts (newly silent, newly unknown, unresolved), the
decision-141 length rows, the codes and the keymap hash, with the same numbers the Python review guards give.

**Why this priority**: Without the guards in the product, no product caller (factory, studio, MCP) can enforce "must
sound", and the verdict cannot name its keymap.

**Independent Test**: Run the command on the planted fixtures (a note moved to an unsounding key, a note moved to an
unprobed key, a note made 2 ticks shorter than O's lane minimum, a note exactly 1 tick short) and compare with the Python
guards field by field.

**Acceptance Scenarios**:

1. **Given** a candidate in which one sounding note of O moved to a key outside every range of its lane, **When** the
   command runs with the keymap, **Then** silent_new is 1, the code `silent_new` is listed, the lane is named and the
   result carries the keymap hash.
2. **Given** a note moved to a key outside the lane's probed ranges, **When** the command runs, **Then** unknown_new is 1
   with the code `needs_probe`, and the note is not counted as silent.
3. **Given** a candidate note 2 ticks shorter than O's shortest note on its lane, **When** the command runs, **Then**
   the length row shows below 1 with the code `needs_length_probe`; a note exactly 1 tick short is counted as
   exempt_one_tick and is not below.
4. **Given** any input, **When** the Python oracle runs on the same files, **Then** every parity field matches.

---

### User Story 2 - Acceptance enforces the product's verdict and names the keymap (Priority: P1)

The acceptance script calls the product command for the silent and length sections and enforces them as it does today
(decision 140 blocks, decision 141 makes the title pending), keeping the Python result as the oracle.

**Why this priority**: The strict verdict must come from product code that the factory and studio share.

**Independent Test**: Run accept.py on the dev fixture contracts with a keymap: the verdict, causes and pending reasons
are unchanged, the silent section names the product as its source and carries `parity: match`, and a planted
disagreement (a product program that reports a different count) makes the verdict inconclusive.

**Acceptance Scenarios**:

1. **Given** a contract and a keymap, **When** accept.py runs, **Then** its verdict and causes equal today's, and the
   silent and length sections carry `source: product`, the keymap hash and `parity: match`.
2. **Given** the product and the oracle disagree, **When** accept.py runs, **Then** the verdict is `inconclusive` with
   the cause `sound parity mismatch` and both results are kept.
3. **Given** no keymap, **When** accept.py runs, **Then** the silent section says it was not measured and the sound
   verdict is pending, never a pass.

---

### User Story 3 - The factory record carries sound with the keymap hash (Priority: P2)

The factory post-step (MG-3657) records, per attempt, a `sound` result with the keymap hash, or `pending (no keymap)`.

**Why this priority**: Delivery and listening need to know which kit the song was checked against.

**Independent Test**: Run the post-step on the funk dev fixture with and without `--keymap`: the record's step event
carries `sound` with counts and the keymap hash, or `pending`; with `--require-sound` and no keymap the song is held
with `factory.sound_pending`.

**Acceptance Scenarios**:

1. **Given** a keymap under which every note sounds, **When** the post-step runs, **Then** the record carries
   `sound: {status: pass, keymap_sha256, silent: 0, unknown: 0}`.
2. **Given** a keymap under which one note is silent, **When** the post-step runs, **Then** the record carries
   `status: fail` with the count, and the song is held with `factory.sound_silent`.
3. **Given** no keymap, **When** the post-step runs, **Then** the record carries `status: pending`, and the song is held
   only with `--require-sound`.

### Edge Cases

- A keymap with a wrong schema, unknown fields, a shift outside -127..127 or a key outside 0..127 is refused (usage error,
  nothing measured), with the same refusals as the Python reader.
- A trigger (key plus shift) outside 0..127 is silent.
- A lane the keymap does not list: a key O's lane already plays sounds, any other key is unknown; in the absolute
  check every note on such a lane is unknown.
- A candidate note with no clear counterpart and no group bound is unresolved (needs review), never 0.
- A whole group moved by 1..2 ticks is bounded by the one reference onset within tolerance, as in the Python guard.
- A lane that is not in O is not length-checked.
- Proven receipt cells (MG-3608) are passed in as a list; a proven cell is not counted.
- An unreadable or non-MIDI file is an input error (exit 3), never a pass.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The Qt-free core MUST read and validate mg.kit.keymap/1 with the same rules as the Python reader (schema,
  allowed top-level and lane fields, shift range, key and range bounds, probed ranges), and compute its hash as the
  sha256 of its canonical JSON (sorted keys, no spaces, non-ASCII escaped).
- **FR-002**: The core MUST decide a written key's state on a lane (ok, silent, unknown) as the Python `key_state` does.
- **FR-003**: The core MUST compute decision-140 newly silent, newly unknown and unresolved notes of a candidate against
  its parent and O, using the product's note events and event pairing (tolerance 2 ticks), the O identity carried along
  the given parent chain when one is given, the group bound for unpaired notes, unmapped lanes and proven cells, with the
  same counts, per-lane maps, by-reference counts, codes and cells as the Python `silent_new`.
- **FR-004**: The core MUST compute the decision-141 length rows (O's lane minimum, candidate minimum, below,
  exempt_one_tick, cleared) and cells with the same values as the Python `length_check`.
- **FR-005**: Note events MUST carry the cc7 and cc11 values in effect at each attack (null when never set), as the
  Python mirror does, without changing the existing `events` command output.
- **FR-006**: `studio sound check CANDIDATE [CHAIN ...] [--parent FILE] [--original FILE] [--keymap FILE]
  [--proven FILE] [--report-only] [--enforce] --json` (CHAIN: O first, then the steps before the parent) MUST report `mg.sound.check/1` {status, keymap_sha256, silent,
  lengths}, where status is `fail` when any `silent_new` note is counted, else `pending` when a keymap is missing (reason
  `no keymap`) or any of `needs_probe`, `needs_review` or `needs_length_probe` is present, else `pass`; a missing
  `--keymap` is never `pass`. `--report-only` marks the sections non-blocking (as `--silent-report-only` does in
  accept.py) without changing the counts or the status. Output keys are sorted and lists ordered as the Python oracle
  orders them, so the same inputs give the same bytes. It reads only and writes nothing; exits: 0 reported, 2 usage
  (including an invalid keymap), 3 unreadable or non-MIDI input, 7 refused (only with `--enforce` and status `fail` or
  `pending`).
- **FR-007**: Without `--parent`, the command MUST run the absolute check (each note's own key state; silent and unknown
  notes counted) used by the factory.
- **FR-008**: accept.py MUST call the product command for its silent and length sections and the Python guards on the
  same inputs, write `source: product`, the keymap hash and `parity: match|mismatch`, and give `inconclusive` with the
  cause `sound parity mismatch` when they differ or the product program is missing. Verdicts and causes on agreeing
  inputs MUST equal today's.
- **FR-009**: The factory post-step MUST accept `--keymap FILE` and `--require-sound`, record `sound` {status,
  keymap_sha256, silent, unknown, lanes} in the attempt's step event, hold the song with `factory.sound_silent` on a
  failing check and, with `--require-sound`, with `factory.sound_pending` when no keymap is given.
- **FR-010**: The core code MUST NOT link Qt or any network code.
- **FR-011**: Tests MUST cover the planted cases of User Stories 1-3 on dev fixtures, and a parity test MUST compare the
  product with the Python oracle on every planted case. A local parity run on the 8 credited steps MUST be recorded in
  this folder (counts and hashes only, no private files).

### Key Entities

- **Kit keymap (mg.kit.keymap/1)**: per lane (code or track name) a shift, sounding ranges and keys, and optional probed
  ranges; its canonical hash names it in every verdict.
- **Sound check result (mg.sound.check/1)**: status, keymap hash, the decision-140 section and the decision-141 section.
- **Cell**: track, written key, velocity, cc7, cc11, shift and, for lengths, gate ticks; what an audibility receipt proves.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On every planted fixture, the product and the Python oracle agree on 100% of the parity fields.
- **SC-002**: On the 8 credited steps, the product and the oracle agree on every parity field (local run, summary
  recorded).
- **SC-003**: accept.py verdicts and causes on the existing acceptance tests are unchanged.
- **SC-004**: Every sound result, in accept and in the factory record, names its keymap hash; a run without a keymap is
  never reported as a pass.

## Assumptions

- The keymap comes from the render setup file the operator passes; the product never reads DAW files.
- MG-3608 receipts are checked by `studio audibility check` as today; this feature only passes the proven cells in.
- The Python guards stay until a later change removes them after parity holds; this feature does not delete them.
