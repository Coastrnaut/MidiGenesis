# Feature Specification: Title-anchored factory briefs and per-parent provenance records

**Feature Branch**: `feat/mg-3686-3687` (group branch with MG-3687)

**Created**: 2026-12-18

**Status**: Draft

**Input**: MG-3686 ledger row (owner decision 225, item N1 "the per-title O-provenance record", research D220-b),
split by owner decision 228(d) (O-4: "split N1 into forward and historical V1->V2 records"; research session
2026-12-17 21:52 EST "approved as recommended", relayed by the PM). Lead brief 2026-12-18: (1) a forward per-parent
provenance record written for every new step; (2) a separate historical V1->V2 record stating V2 was made by Codex Music
A sessions plus Music B submissions, built from the existing files and hashes, unknowns marked unknown. R10-8 and O-5
are withdrawn (reframe-mgchart-study2.md, correction of 12-18) and are not built here.

Background (research/paper, mgchart-manuscript.md section 3): every O-based figure is measured against the V2 revision
of 12-15. The reply texts and V2 must never be joined as one "reply to final" chain until a per-title record links
reply, factory MIDI and V2.

## Clarifications

### Session 2026-12-18

These were resolved autonomously with the recommended option, under the standing autonomy rule. Each is a
reversible decision.

- Q: How does accept find the forward record of a parent that is not O? → A: Through an optional `provenance` path on
  the contract's parent entry, relative to the contract's folder, like the other pinned paths. There is no global
  search.
- Q: How does accept decide that a parent "is O"? → A: The parent's pinned chart and MIDI sha256 both equal the
  original's.
- Q: Where does the post-step find the runner's send record for a reply? → A: The runner's attempt `record.json` in
  the reply's folder, as MG-3681 reads it. If it is absent or unreadable, every send field is `unknown`.
- Q: Which bytes give the arm hash? → A: The run pin's `arm` object (run.json), hashed as its JSON text exactly as
  pinned. If there is no run pin, `arm_sha256` is `unknown`.
- Q: Should accept refuse every parent that is not O and has no record, when Music's current contracts carry no
  parent id? → A: No, not by default. Accept always refuses `provenance_mismatch`. It refuses `provenance_missing` for
  the factory cohort, or with `--require-provenance`; any other missing parent is reported as `missing`. This keeps
  Music's existing accept runs unchanged (lead guard rail, 2026-12-18) and is a reversible lead decision to report.
- Q: What is the historical inventory format? → A: A tab-separated file with one row per title: title, v1_chart,
  v1_midi, v2_chart, v2_midi, submission. Empty cells are allowed and become `unknown`. Paths are relative to the
  inventory's folder.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A factory reply becomes a new parent with its own provenance (Priority: P1)

An operator anchors a factory brief to an existing title, for example funk 058. The factory sends it, and the post-step
builds the chart and MIDI from the delivered reply. The reply becomes a new parent of that title in the factory cohort,
kept apart from the O cohort. Before anything else can use it, a provenance record exists beside it. The record says
which brief and prompt were sent, under which arm and CLI version, which reply came back, each transformation from the
reply to the credited MIDI with the bytes before and after, and which export is credited.

**Why this priority**: without it a factory parent cannot be told apart from an O parent, and a chain from a reply to a
final song cannot be checked (decision 225 N1, D220-b).

**Independent Test**: on a synthetic run (mock route), post a reply for a title-anchored cell. Check the record's
fields against the run record and the attempt files; change one byte of the chart and check that the record check
fails.

**Acceptance Scenarios**:

1. **Given** a pool cell that names an existing title and its parent pair digests, **When** the run sends it and the
   post-step builds the attempt, **Then** the attempt folder holds a provenance record whose cohort is `factory`.
   The record names:
   - the anchored title;
   - the brief and request hashes;
   - the arm label and arm hash;
   - the CLI version;
   - the reply sha256;
   - the transformations reply -> chart and chart -> MIDI, each with before and after sha256;
   - the credited export (MIDI sha256 and credit text).
2. **Given** a reply posted without a runner record beside it (a hand-supplied reply), **When** the post-step writes
   the record, **Then** every field that cannot be read from a file is `unknown`, and the field is listed in the
   record's `unknown` list. Nothing is filled in from defaults.
3. **Given** a cell without an anchor, **When** it is posted, **Then** the record is still written, with anchor `none`.
4. **Given** an existing provenance record, **When** a later step makes a new parent from it (a morph or experiment
   step, or a later attempt), **Then** a step record is written that names the previous record's digest, the operation,
   and the before and after hashes of chart and MIDI.

---

### User Story 2 - Accept and the reprover refuse a parent with no provenance (Priority: P1)

A reviewer runs accept, or a re-proof, on a song made from a parent. A parent that is not O must carry a provenance
record that matches its bytes. Otherwise the run is refused with a named code, before anything is reported as a pass.

**Why this priority**: this is the check that keeps unrecorded parents out of the evidence (decision 225 acceptance).

**Independent Test**: synthetic contracts and re-proof plans, each with a parent that has:
- a matching record;
- a record for different bytes;
- no record at all;
- O as the parent.

**Acceptance Scenarios**:

1. **Given** an accept contract whose parent is not O, the parent carries a forward record, and the record's credited
   pair equals the parent's pinned chart and MIDI hashes, **When** accept runs, **Then** the provenance section reads
   `forward` and the verdict is decided as before.
2. **Given** the same contract with a record for other bytes, **When** accept runs, **Then** it is refused with
   `provenance_mismatch`.
3. **Given** a parent that is not O, has no record and has no step id, **When** accept runs with
   `--require-provenance`, **Then** it is refused with `provenance_missing`. **When** it runs without the flag,
   **Then** the provenance section reads `missing` and nothing else changes. Music's existing contracts keep their
   results; Music opts in by passing the flag.
4. **Given** a parent in the factory cohort (the contract says `cohort: factory`) with no forward record, **When**
   accept runs, **Then** it is refused with `provenance_missing`, even when the parent has a step id.
5. **Given** a parent that is O (the parent pair equals the original pair), **When** accept runs, **Then** the
   provenance section reads `historical`. With a historical record, the section reports that title's entry, whose
   transform may be unknown. O is never refused for missing provenance.
6. **Given** a parent that is not O but has a step id from Music's step records, **When** accept runs, **Then** the
   provenance section reads `legacy_step_record` and nothing is refused. The step chain checks stay as they are.
7. **Given** a re-proof song item that names a parent chart, **When** the item has no `parent_provenance` file, or that
   file's credited chart differs from the parent chart, **Then** the item is quarantined with
   `reprove.parent_provenance`.
8. **Given** a re-proved attempt that holds its own provenance record, **When** the re-run hashes differ from the
   record, **Then** the item is quarantined with `reprove.provenance_mismatch`. An older attempt without a record
   reports `provenance: absent` and is not quarantined for that.

---

### User Story 3 - A historical V1->V2 record that invents nothing (Priority: P2)

Research and the paper need one record per title of how the V1 install became the V2 revision of 12-15 (O). It must
state who made V2 and must never claim more than the files show.

**Why this priority**: the paper's O definition and the AI-use statement depend on it (decisions 228d, 228e), but no
check blocks on it.

**Independent Test**: a synthetic inventory of four titles:
- one whose V2 chart equals a listed Music B submission;
- one with a submission that differs from V2;
- one with a missing V1 file;
- one with neither.

The record must say exactly what the files show and `unknown` everywhere else.

**Acceptance Scenarios**:

1. **Given** an inventory (title, V1 chart and MIDI paths, V2 chart and MIDI paths, optional Music B submission path)
   and existing files, **When** the historical record is built, **Then** each title lists the sha256 of every file
   that exists, and `unknown` for each one that does not.
2. **Given** a submission file whose sha256 equals the V2 chart's, **When** the record is built, **Then** that
   title's transform reads `music_b_submission_installed_unchanged`.
3. **Given** a title with no matching submission, **When** the record is built, **Then** its transform reads
   `unknown`, with the note that the edit was made in a Codex Music A session and is not recorded per edit.
4. **When** the record is built, **Then** its header carries the fixed makers statement: V2 is the revision of 12-15
   made by the Codex Music sessions under the owner's direction:
   - Music A coordinated and installed it;
   - three Codex workers contributed;
   - Music B supplied 80 submissions, 63 installed unchanged and 17 superseded.

   The header also gives the counts of titles, known transforms and unknown transforms.
5. **Given** the same inputs, **When** the record is built twice, **Then** the bytes are identical.

### Edge Cases

- A runner record whose reply sha256 differs from the reply file posted: the forward record says `reply_mismatch` and
  lists both hashes. The post-step's own refusal rules are unchanged.
- A step record whose parent record digest does not match the file it names: the record check fails with
  `provenance_chain`.
- A historical inventory row naming a path under the holdout: refused, as every factory input is (holdout path rule).
- An anchored title whose stated parent digests do not match the anchored parent files given to post: the record keeps
  the stated digests and adds `anchor_mismatch`. The cell still runs; anchoring is a label, not a gate.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A pool cell MAY name an anchor: the title id of an existing title and, optionally, its parent chart and
  MIDI sha256 (64 hex digits each). A malformed anchor is refused with `factory.pool`. The run's attempt record carries
  the anchor unchanged.
- **FR-002**: The post-step MUST write a forward provenance record (`mg.provenance.forward/1`) as `provenance.json` in
  every attempt it makes, beside the attempt's other files and before the post-step returns. It MUST register the file
  in the song's MG-3659 record. It MUST NOT be part of `post.json`, so existing post records and re-proof comparisons
  stay byte-identical.
- **FR-003**: The forward record MUST hold:
  - cohort (`factory` for a reply, `step` for a later step);
  - title and anchor;
  - send: brief_sha256, request_sha256, arm label, arm_sha256, route, cli_version, reply_sha256 and the runner
    record's sha256;
  - transformations, in order, each with name, before_sha256 and after_sha256;
  - credited export: midi_sha256 and credit text;
  - the parent pair: chart and MIDI sha256;
  - `unknown`, the list of fields that could not be read;
  - `sha256`, the digest of the record without that field.
- **FR-004**: A step command MUST write a step record (cohort `step`) for any later step. It takes:
  - the parent record;
  - the operation name;
  - the before and after chart and MIDI files.

  The new record names the parent record's sha256, and the step's after-pair becomes the new credited pair.
- **FR-005**: A record check MUST take a record and a chart and MIDI pair. It reports one of:
  - `ok`;
  - `provenance_mismatch` (the pair is not the credited pair);
  - `provenance_changed` (the record's own digest is wrong);
  - `provenance_chain` (a named parent record does not match).
- **FR-006**: Accept MUST classify the parent as `historical` (parent pair equals original), `forward` (a record named
  in the contract, checked by FR-005), `legacy_step_record` (a step id, not the factory cohort) or missing. It MUST
  refuse `provenance_mismatch` always, and `provenance_missing` for a factory-cohort parent or when
  `--require-provenance` is given. These refusals happen before any verdict is reported. Without the flag, any other
  missing parent is reported as `missing` and is not refused. These provenance fields are
  the only change to accept's output; every score and guard value is unchanged.
- **FR-007**: The reprover MUST quarantine:
  - a song item with a parent chart and no matching `parent_provenance`, with `reprove.parent_provenance`;
  - an attempt whose own record disagrees with the re-run, with `reprove.provenance_mismatch`.

  An attempt with no record reports `provenance: absent` and is not quarantined for it.
- **FR-008**: A historical command MUST build `mg.provenance.historical/1` from an inventory file. It records only the
  sha256 of files that exist, plus `unknown`. The transform is `music_b_submission_installed_unchanged` only when the
  submission's sha256 equals the V2 chart's; otherwise it is `unknown`. The header carries the fixed makers statement
  and the counts. It never infers an edit from a diff or from the title. The output is deterministic.
- **FR-009**: No score, delta, guard value, verdict number, judge number, census count or MIDI byte may change.
  Records are added beside existing outputs, and refusals apply only to the cases in FR-006 and FR-007.
- **FR-010**: Record building and checking MUST live in the Qt-free core. The CLI and accept call it. No network,
  model call or new process is added, beyond accept's existing calls to the product binary.
- **FR-011**: The historical record over the real 200 titles is a private output (MidiGenesis-tmp or MidiGenesis-out).
  The repository holds the code, the schema and synthetic fixtures only.

### Key Entities

- **Forward record**: one parent's provenance from send to credited export, or one step's from its parent record.
- **Historical record**: per title, the V1 and V2 hashes and a transform that is either a matched submission or
  unknown, under one makers statement.
- **Anchor**: the existing title a factory brief is written for, with its optional parent digests.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of attempts made by the post-step carry a provenance record whose credited pair equals the
  attempt's chart and MIDI.
- **SC-002**: Each refusal and quarantine code of User Story 2 is reproduced by one planted case. The O, forward and
  legacy-step-record cases pass with unchanged verdicts.
- **SC-003**: On the synthetic inventory, exactly the titles whose files show it get a known transform; all others read
  `unknown`; two builds are byte-identical.
- **SC-004**: The existing accept, factory post, reprove and factory run tests pass unchanged, apart from the added
  provenance fields. No golden or score fixture changes.

## Assumptions

- O's provenance is the historical record: O is never refused for lacking a forward record. The historical record's
  per-title transforms are mostly `unknown`, which is the honest state (R10-1: no record ties each edit to a session).
- Music's existing step records (step ids in its private ledger) are accepted as legacy provenance and reported as
  such. New steps get forward step records once their writers call the step command. Wiring Music's experiment scripts
  to it is Music's choice and is not changed here.
- The makers statement is fixed text from R10-1 as refined by research (reframe-mgchart-study2.md). It changes only by
  a later owner decision.
- R10-8 and O-5 (storing the CRLF industrial guide bytes) are withdrawn and not built.
