# Feature Specification: Re-proof of prototype factory songs and title steps on the gated build (MG-3680)

**Feature Branch**: `feat/mg-3680-gated-reproof` (spec folder `specs/3680-mg-3680-gated-reproof`)

**Created**: 2026-12-17

**Status**: Draft

**Input**: Ledger MG-3680: "factory reprove re-runs the post-step on the archived reply bytes with no model call; each
re-proof records both build ids and binary hashes; scores match at 1e-12 and decisions exactly, or the item is quarantined
with the difference; prototype records keep purpose dev; steps made on one build and scored on another are listed and bound
per build". Sources: Codex R9-15 (re-prove archived bytes without repeating external calls, preserve the original purpose,
record both builds, quarantine mismatched-build claims until made/scored parity is proved, never convert smoke into study
data) and R9-28 (per step, both build ids and an immutable binary identity). Predecessors: MG-3657 (post-step), MG-3659
(song record), MG-3652 (binding record).

## Background

Prototype factory songs and Music's title steps were made and scored on prototype builds. Before any of them can count on
the gated build, the same archived bytes must give the same results there. Asking the model again would produce a new song,
not a proof, so the re-proof reuses the archived reply bytes and repeats only the deterministic work: the chart check, the
MIDI build, the judge, likeness and the binding checks. Where the results differ, the item is set aside (quarantined) with
the exact difference, never silently accepted. A step that was made on one build and scored on another is a claim with two
build identities; it stays quarantined until parity between them is shown.

## Clarifications

### Session 2026-12-17

- Q: What does the re-proof take as its list of items? → A: one plan file (`mg.factory.reprove.plan/1`) listing items of
  two kinds: `song` (a factory song folder, an MG-3659 record with MG-3657 attempts) and `step` (a title step: chart, MIDI
  and its mg.binding/1 record). Paths in the plan are relative to the plan file's folder.
- Q: Which attempt of a song is re-proved? → A: the attempt the item names; by default every attempt of the song, oldest
  first, each as its own result.
- Q: What counts as "scores" and what as "decisions"? → A: every number in the archived post record (or verdict) is a score
  and matches when |a - b| <= 1e-12 x max(1, |a|, |b|); everything else (text such as state, reason codes, verdicts and
  hashes, true/false, empty values, the set of keys and the length of lists) is a decision and must be equal exactly.
- Q: How are catalogue inputs compared, since their keys contain the path as typed? → A: by their hashes: the sorted list
  of catalogue hashes must be equal; the path text is not part of the proof.
- Q: What is the "made" build of a song and of a step? → A: a song's made build is its record header `build` (id
  `version@commit`, binary hash `build.program_sha256` when the header has it, else `unknown`). A step's made build is given
  in the plan item (`made_build {id, program_sha256}`); its scored build is the binding's `build` (`id`, binary hash
  `reader_sha256`, else `unknown`). The re-proving build is the running program (`version@commit` and the sha256 of its own
  executable).
- Q: Are a step's accept scores re-computed by the product? → A: no. accept.py stays the independent acceptance tool
  (MG-3657 FR-013). The product re-builds the step's MIDI from its chart and checks the binding; when the plan names a
  verdict produced by accept.py on the gated build (`reverdict`), the product compares it with the archived verdict by the
  same rule. Without it the step reads `not_rescored` and is quarantined.
- Q: What clears a build-split quarantine? → A: (revised 2026-12-17, lead relaying Codex round 9 follow-up) only a
  made/scored parity proof: the plan item gives `made_verdict`, the verdict accept.py made on the made build for the same
  bytes; it must equal the archived (scored-build) verdict by the FR-005 rule (decisions exactly, numbers within 1e-12 of
  their size), and the step's own re-proof must pass. Every nonzero number difference, also one within tolerance, is
  disclosed as drift. Without a proof, or with a failing one, the step stays quarantined with `reprove.build_split`.
- Q: Which known cases are named? → A: the steps 023-s003, 026-s003 and 131-s003 (made on one build, scored on another)
  are the named quarantine cases; tests use dev stand-ins with those ids, never the private charts.
- Q: Where is the report written? → A: to a new output folder named by `--out` that must not exist yet and must not lie
  inside any song folder of the plan, so no song record gains an unrecorded file.
- Q: Does a missing or unreadable file named by one item stop the whole run? → A: no; that item is quarantined with
  `reprove.input_mismatch` naming the file, and the other items continue. Only an unreadable or invalid plan, or an output
  failure, stops the run (exit 3 or 2).
- Q: Which MIDI credit text is used when re-building, since the post record does not store it? → A: the plan item's
  `credit`, default `MG Chart` (the post-step's default); a different credit shows up as a MIDI hash difference.
- Q: How large may a plan be, and how is the report written? → A: at most 10000 items and a 16 MiB plan file; the report is
  written to a temporary name in the new folder and renamed into place, so a stopped run leaves no partial reprove.json.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Re-prove a prototype factory song on the gated build (Priority: P1)

An engineer has a song folder made on a prototype build. They run the re-proof on the gated build with the same catalogue
and parent inputs. The post-step runs again on the archived reply bytes, nothing is sent to any model, and the report says
the song is reproved, naming both builds and their binary hashes.

**Why this priority**: this is the core of the acceptance: no song from a prototype build counts until this passes.

**Independent Test**: a dev fixture song posted by the current build is re-proved; the report lists it as `reproved` with
zero differences and both build identities.

**Acceptance Scenarios**:

1. **Given** a song folder with a first attempt posted from a fixture reply, **When** the re-proof runs on it, **Then** the
   item is `reproved`, its difference list is empty, the made and re-proving builds are both recorded with id and binary
   hash, and the exit code is 0.
2. **Given** the same song, **When** the re-proof runs, **Then** the song folder's files and its record check are unchanged
   (no new file, no new event).
3. **Given** a song folder whose record header says `purpose: dev`, **When** it is re-proved, **Then** the item reports
   `purpose: dev`, and no output of the re-proof names any other purpose for it.

---

### User Story 2 - Quarantine a song whose results differ (Priority: P1)

When the re-run gives a different score, a different decision, or the archived files do not match the record, the item is
quarantined, and the report shows the exact place and both values.

**Why this priority**: a silent pass of a changed result is the failure this feature exists to prevent.

**Independent Test**: planted fixtures: an archived post record with one number changed by 1e-6, one with a number changed
by 1e-15, one with a reason code changed, one with a reply file that no longer matches its recorded hash.

**Acceptance Scenarios**:

1. **Given** an archived post record whose one judge number differs from the re-run by more than 1e-12 (relative to its
   size), **When** re-proved, **Then** the item is `quarantined` with code `reprove.score_differs` and the difference names
   the path, the archived value and the re-proved value; the exit code is 5.
2. **Given** a number that differs by 1e-15, **When** re-proved, **Then** the item is `reproved`.
3. **Given** a changed decision (state, a reason code, a hash or a missing key), **When** re-proved, **Then** the item is
   `quarantined` with `reprove.decision_differs` and the difference listed.
4. **Given** an archived reply file whose sha256 differs from the one the post record names, or a song record that does not
   check clean, **When** re-proved, **Then** the item is `quarantined` with `reprove.input_mismatch` or
   `reprove.record_problem` and nothing is re-run for it.
5. **Given** an input named in the post record (catalogue, parent chart, binding, coverage receipt or pin) that the plan
   item does not supply, or supplies with different bytes, **When** re-proved, **Then** the item is `quarantined` with
   `reprove.input_mismatch` naming the input.

---

### User Story 3 - Re-prove a title step and list build splits (Priority: P2)

A title step (a chart, its MIDI and its binding) is listed in the plan with the build it was made on. The re-proof rebuilds
the MIDI from the chart on the gated build, checks the binding against the bytes, compares a fresh accept.py verdict when
one is given, and lists every step whose made build differs from its scored build, bound to both.

**Why this priority**: title steps are the census inputs; the made-versus-scored split covers three known steps.

**Independent Test**: synthetic steps: one whose MIDI re-builds to the same bytes with a matching binding and an equal
re-verdict (reproved); one made and scored on different builds (quarantined, listed under build splits); one whose MIDI
differs; one without a re-verdict.

**Acceptance Scenarios**:

1. **Given** a step whose chart re-builds to its MIDI bytes exactly, whose binding is bound to those bytes, whose made build
   equals the binding's build, and whose re-verdict equals the archived verdict by the score and decision rule, **When**
   re-proved, **Then** the item is `reproved` with made, scored and re-proving builds recorded.
2. **Given** a step whose made build id differs from its binding's build id, **When** re-proved, **Then** the item is
   `quarantined` with `reprove.build_split`, and the report's `build_splits` list names the step with both builds (id and
   binary hash).
3. **Given** a step whose re-built MIDI differs from its archived MIDI, **When** re-proved, **Then** it is quarantined with
   `reprove.midi_differs` and both MIDI hashes.
4. **Given** a step whose binding does not match its bytes, **When** re-proved, **Then** it is quarantined with
   `reprove.binding` and the MG-3652 binding code.
5. **Given** a step without a re-verdict, **When** re-proved, **Then** it is quarantined with `reprove.not_rescored`.

---

### User Story 4 - A durable, honest report (Priority: P2)

The report is written once into a new folder, names the plan's bytes, the re-proving build, every item with its state,
builds, purpose and differences, and the totals; it is never overwritten.

**Independent Test**: the report exists after a run; a second run into the same folder is refused; the plan hash in the
report equals the plan file's sha256.

**Acceptance Scenarios**:

1. **Given** a finished re-proof, **Then** `reprove.json` holds the plan sha256, the re-proving build, one entry per item
   (and per attempt for songs) and counts of reproved and quarantined items.
2. **Given** an output folder that already exists, or one inside a song folder of the plan, **When** the re-proof runs,
   **Then** it is refused with `factory.usage` and nothing is written.

### Edge Cases

- A song with no attempts: the item is quarantined with `reprove.input_mismatch` ("no attempt to re-prove").
- A plan item naming an attempt that does not exist: refused as `factory.usage` before anything is written.
- An attempt held by the post-step: it is re-proved like any other; equal holds are a match (the decision is the hold).
- A held attempt with no MIDI (check error): the re-run must also build nothing; any difference is a decision difference.
- A step chart that fails the chart check on the gated build: quarantined with `reprove.midi_differs` (no MIDI built).
- Paths through the product holdout guard: any plan path or the output folder inside the holdout is refused
  (`factory.holdout_path`, exit 3).
- An archived number stored as an integer and re-proved as the same integer: equal.
- NaN or infinite values do not occur in JSON; a value of a different type at the same place is a decision difference.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001** `midigenesis factory reprove --plan FILE --out DIR` MUST read a plan (`mg.factory.reprove.plan/1`) with items
  `{id, kind: song|step, ...}`; unknown kinds, duplicate ids, missing required fields or unknown attempts are refused with
  `factory.usage` (exit 2) before anything is written.
- **FR-002** For a `song` item (`dir`, optional `attempt`, `catalogues`, `parent_chart`, `binding`, `coverage`, `pins`
  NAME→FILE, `credit` defaulting to `MG Chart`, `keymap` (MG-3678 kit key map), `require_sound` default false), the re-proof MUST first check the song record (MG-3659 check); a record problem quarantines every
  attempt of the item with `reprove.record_problem` and the problem codes.
- **FR-003** For each re-proved attempt the re-proof MUST read `reply.txt` and `post.json`, check the reply's sha256 against
  the post record's `inputs.reply`, check every other recorded input against the plan item's files (`reprove.input_mismatch`
  on any missing or different input; every such problem is listed, and the re-run is skipped when any is found), and then run the same post-step computation as MG-3657 on the archived reply bytes
  with the recorded dialect, kind, parent attempt, rule set, owner order and joined-reply mark (MG-3681; the runner's
  attempt record is not part of the archive), in memory only.
- **FR-004** The re-run MUST make no model call, open no network connection, start no other program, and write nothing into
  any song folder; it reads the archived bytes and writes only the report.
- **FR-005** The re-run post record MUST be compared with the archived one: numbers match when
  |a - b| <= 1e-12 x max(1, |a|, |b|); all other values, key sets and list lengths must be equal; catalogue inputs are
  compared as the sorted list of their hashes. A number difference quarantines the attempt with `reprove.score_differs`,
  any other with `reprove.decision_differs`; every nonzero number difference within tolerance is disclosed in the
  result's `drift` list (path, both values), never silently dropped; each difference records `path` (JSON pointer), `archived` and `reproved`
  values and its `kind` (`score`, `decision`, `missing`, `extra`). At most 200 differences are listed per result; beyond that the result says
  `differences_truncated: true` and the counts of each kind.
- **FR-006** For a `step` item (`dialect`, `chart`, `midi`, `binding`, optional `verdict` defaulting to `verdict.json`
  beside the binding, optional `reverdict`, required `made_build {id, program_sha256}`, optional `credit`), the re-proof
  MUST re-build the MIDI from the chart with the product chart builder and compare bytes (`reprove.midi_differs`), check the
  binding against the chart and MIDI bytes with the MG-3652 check (`reprove.binding`, with the binding code), check that the
  archived verdict's sha256 equals the binding's `verdict.sha256` (`reprove.input_mismatch`), compare the re-verdict with the
  archived verdict by the FR-005 rule (`reprove.score_differs` or `reprove.decision_differs`), and quarantine a step without
  a re-verdict with `reprove.not_rescored`.
- **FR-007** Every item result MUST record its builds: `made` and `reproved` for songs, `made`, `scored` and `reproved` for
  steps, each as `{id, program_sha256}`; an unknown binary hash reads `unknown`. The re-proving build is the running
  program's `version@commit` and the sha256 of its executable.
- **FR-008** A step whose made build id differs from its scored build id MUST be quarantined with `reprove.build_split` and
  listed in the report's `build_splits` with both builds and its parity state (`not_proved`, `failed` or `proved`), until
  a parity proof clears it: the item's `made_verdict` equals the archived verdict by the FR-005 rule and the step has no
  other code; then the split stays listed with `parity: proved` and its drift; a song whose record header build differs from the build named by
  its plan item's optional `scored_build` is listed the same way.
- **FR-009** Each item result MUST record the purpose of its source unchanged (a song's record header `purpose`; a step's
  binding credit label and the plan item's optional `purpose`); the re-proof never writes or changes a purpose, and the
  report states `purpose_changed: false`.
- **FR-010** The report `reprove.json` (`mg.factory.reprove/1`) MUST hold the plan sha256, the re-proving build, the items
  (state `reproved` or `quarantined`, codes, differences, builds, purpose), `build_splits` and the totals. It is written
  once into a new folder; an existing folder, a folder inside any song folder of the plan, or a holdout path is refused.
- **FR-010a** A file named by an item that is missing or unreadable quarantines that item with `reprove.input_mismatch`
  and the run continues; a plan over 10000 items or 16 MiB is refused with `factory.usage`; `reprove.json` is written to a
  temporary name and renamed into place.
- **FR-011** Exit codes: 0 when every item is reproved, 5 when any is quarantined, 2 usage, 3 input or output failure.
- **FR-012** The re-proof logic (plan reading, comparison, step and song re-runs) MUST live in the Qt-free core; the
  post-step's own computation is shared, not copied, so a re-proof and a post always compute the same record.
- **FR-013** Tests use dev and synthetic fixtures only and plant each quarantine case of User Stories 2 and 3.

### Key Entities

- **Re-proof plan** (`mg.factory.reprove.plan/1`): the list of song and step items with their input files.
- **Re-proof report** (`mg.factory.reprove/1`): per item and attempt, the state, codes, differences, builds and purpose.
- **Build identity**: `{id: version@commit, program_sha256}`.
- **Difference**: `{path, kind, archived, reproved}`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001** A song posted from a fixture reply and re-proved on the same build is reproved with 0 differences.
- **SC-002** Each planted case (score off by 1e-6, decision changed, reply changed, input missing, record broken, MIDI
  changed, binding mismatched, build split, no re-verdict) is quarantined with its own code; a score off by 1e-15 is
  reproved.
- **SC-003** After a re-proof, every song folder of the plan checks clean and holds exactly the files it held before.
- **SC-004** 100% of item results name both (songs) or all three (steps) builds with an id and a binary hash or `unknown`.
- **SC-005** 100% of item results keep their source purpose; a dev record is reported as dev.
- **SC-006** The dev stand-ins 023-s003, 026-s003 and 131-s003 stay quarantined with `reprove.build_split` without a
  parity proof or with a failing one; a stand-in with a passing proof is reproved with `parity: proved` and its drift
  disclosed.

## Assumptions

- The gated build is whichever build runs the command; choosing and freezing it is the gate's work (R9-28), not this
  feature's.
- accept.py runs outside the product; its fresh verdict on the gated build is supplied as a file.
- Fixtures are synthetic charts and replies under tests/; no Music chart, MidiGenesis-tmp or MidiGenesis-out file is used.
- The post record holds no time or host-dependent field, so an unchanged build reproduces it exactly.
