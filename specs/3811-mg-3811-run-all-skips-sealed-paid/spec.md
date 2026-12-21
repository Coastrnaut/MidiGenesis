# Feature Specification: A full evidence run skips sealed and paid entries and records them as not run (MG-3811)

**Feature Branch**: `feat/g-lab-4` (spec folder `specs/3811-mg-3811-run-all-skips-sealed-paid`)

**Created**: 2026-12-21

**Status**: Draft

**Input**: User description: "MG-3811. A full `mg_evidence run-all` (no named entry), and reproduce and release assemble
which start it, skip sealed and paid entries and record them as not_run with the reason; a named entry and its
dependencies are still refused; dependents of a skipped entry are not_run and name it; all reports state the counts and
the skipped list. Planted roots only."

Source: ledger MG-3811, with research's ruling of 2026-12-21. Predecessor: MG-2084. For the full set only, this replaces
the refusal of MG-2084 AC-1; everything else of MG-2084 stays. The entry registry and the registered entries do not
change, and no E26 rerun is started for this: a rerun on a set with skipped entries needs a deviation record.

## Clarifications

### Session 2026-12-21

Autonomous run: each question was answered with the recommended default, recorded as a reversible agent decision within
research's ruling.

- Q: What is the outcome of a full run that skipped entries and had no failure? → A: `complete`, as for the entries a run
  has always left out for their cost class. The word speaks of the run's own work; beside it stands the coverage with the
  skipped list, and no text calls the set full. A new outcome word would break every reader of the old ones.
- Q: When do the reports carry the coverage? → A: When a full run holds at least one sealed or paid entry. Then the list
  also names entries left out for their cost class and what depends on them, so the numbers add up. Without a sealed or
  paid entry nothing is added, and the `counts` of the summary stay as they were (FR-009).
- Q: What does a dependent of a skipped entry look like? → A: Status `not_run`, reason `depends on skipped <ids>`, with
  its direct skipped dependencies named. The older status `blocked_by` stays for a failure, a changed entry text and an
  entry left out for its cost class only.
- Q: Which committed results does a reproduction hold against skipped entries? → A: None. Their files are not compared
  and they are listed as skipped, never as reproduced. A rendered table is still compared; its lines that name a skipped
  entry, and the line with the hash over such a table, are left out and counted. A line that names no skipped entry but
  rests on one still shows as a difference: that is the truth about a partial rerun.
- Q: What does the release show for a skipped entry? → A: `not_run` with the reason, and no outcome and no p values,
  also when an older committed result exists.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A full run works beside sealed and paid entries (Priority: P1)

An operator starts `mg_evidence run-all` without naming an entry. Today the whole set is refused because two of its
entries are sealed. Now the run leaves out each sealed and each paid entry, records it as `not_run` with the reason, and
runs the rest.

**Why this priority**: without it there is no full run at all.

**Independent Test**: a planted root with one ordinary, one sealed and one paid entry and a stand-in runner that writes
down every entry it is started for.

**Acceptance Scenarios**:

1. **Given** a planted set with a sealed entry, **When** the full run is started, **Then** the sealed entry is never
   started and is recorded `not_run` with reason `holdout_sealed`, and the ordinary entry ran.
2. **Given** a planted set with an entry whose record shows provider spend, **When** the full run is started, **Then**
   that entry is never started, nothing is sent, and it is recorded `not_run` with reason `paid_run_of_record`.

### User Story 2 - A named entry is still refused (Priority: P1)

An operator names an entry with `--only`. If it, or anything it needs, is sealed or paid, the command refuses as before.

**Why this priority**: skipping must not become a quiet way around the guard for a named entry.

**Independent Test**: the same planted root with `--only`.

**Acceptance Scenarios**:

1. **Given** the planted set, **When** the sealed entry, the paid entry or an entry that depends on one of them is named,
   **Then** exit 7, no entry starts and nothing is written.

### User Story 3 - What depends on a skipped entry is not run either (Priority: P1)

An entry that reads the result of a skipped one cannot run. It is recorded `not_run` and names the dependency. An older
record of either is not used in its place.

**Why this priority**: otherwise a result would rest on data the run does not have.

**Independent Test**: planted entries that depend on the sealed one, directly and through another, with older results in
place that could be reused.

**Acceptance Scenarios**:

1. **Given** an entry that depends on a sealed one and has an older result, **When** the full run is started, **Then** it
   is `not_run`, its reason names the dependency, and it neither runs nor counts as reused.
2. **Given** a run folder that already holds a record of an entry which is skipped now, **When** the run is resumed,
   **Then** it is refused and nothing in the folder changes.

### User Story 4 - Every report says what was left out (Priority: P1)

A reader of the run summary, the bundle, the reproduction report or the release sees how many entries ran, how many were
skipped, which ones and why.

**Why this priority**: a partial set must never be read as a complete one.

**Independent Test**: the reports of a planted run, reproduction and release with one sealed entry and one dependent.

**Acceptance Scenarios**:

1. **Given** a full run with skipped entries, **When** its summary, bundle, reproduction and release are written,
   **Then** each states the number of registered entries, of entries that ran, of reused and of skipped ones, and lists
   each skipped entry with its reason.
2. **Given** the same, **When** the reports count passed or reproduced entries, **Then** no skipped entry is among them.

### Edge Cases

- An entry that is sealed and paid: recorded as sealed.
- Every entry is skipped: the run ends with 0 entries run and all of them listed.
- The self-check before the run fails: a skipped entry keeps its own reason.
- The sealed list is missing or damaged: the full run is refused, as before.
- No entry is sealed or paid: all output is the same, byte for byte, as before this feature.
- A dry run starts nothing and is not guarded; its plan does not know about skipped entries, as before.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A run of the full set MUST never start an entry that the MG-2084 guard holds sealed or paid.
- **FR-002**: Such an entry MUST be recorded `not_run` with reason `holdout_sealed`, or else `paid_run_of_record`.
- **FR-003**: When an entry is named, a sealed or paid entry in it or its dependencies MUST still refuse the run (exit 7,
  the codes of MG-2084) before anything is written.
- **FR-004**: An entry that depends, directly or through others, on a sealed or paid entry MUST be recorded `not_run` with a
  reason that names the dependency, whatever older results exist.
- **FR-005**: A resumed run whose folder holds a record of an entry that is skipped now MUST be refused (exit 7,
  `evidence.refused.skipped_record`) with the folder unchanged.
- **FR-006**: The run summary, the bundle, the reproduction report and the release (manifest, README and printed summary)
  MUST state the numbers of registered, run, reused and skipped entries and list every skipped entry with its reason.
- **FR-007**: No report may count a skipped entry as complete, passed or reproduced, or show an older outcome of it as
  this run's; the README MUST NOT promise to reproduce every number when entries were skipped.
- **FR-008**: The reproduction MUST compare only entries that were run again; it lists the skipped ones apart, and it
  reports how many table lines that name a skipped entry were left out of the comparison.
- **FR-009**: Without a sealed or paid entry in the set, all outputs MUST be byte-identical to those before this feature.
- **FR-010**: No option may start a skipped entry.

### Key Entities

- **Skipped entry**: an entry that a full run did not start because it is sealed or paid, because it depends on such an
  entry, or because its registered cost class is not offline.
- **Coverage**: the numbers of registered, run, reused and skipped entries, and the skipped list.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the planted roots 0 sealed or paid entries are started by a full run, and all other independent entries
  run (tests `evidence.run_all_skips_sealed`, `evidence.run_all_skips_paid`).
- **SC-002**: 100% of the planted named attempts are refused with nothing written (test
  `evidence.run_all_named_sealed_refused`).
- **SC-003**: 0 dependents of a skipped entry run or use an older record (test
  `evidence.run_all_dependent_of_skipped_not_run`).
- **SC-004**: Every one of the four reports states the four numbers and the full skipped list, and the numbers add up to
  the registered ones (test `evidence.run_all_skipped_counts_reported`).
- **SC-005**: The existing run, reproduction, bundle and release tests pass without a changed expected output; the one
  exception is the MG-2084 test case for the full set, which this feature replaces.

## Assumptions

- "Paid" is what MG-2084 defines: the run of record has provider spend. An entry whose registered cost class is not
  offline was already never started; it keeps its reason and status and is listed as skipped too.
- Statistics over the committed results (families, claims) are computed as before and are outside this feature.
- Tests use planted roots with stand-in runners. E43 and E63 are never run, and no other sealed list is named.
