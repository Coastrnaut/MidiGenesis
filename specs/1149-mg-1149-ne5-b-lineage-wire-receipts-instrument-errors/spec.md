# Feature Specification: NE5' b, lineage, wire receipts, instrument-error classes, frozen version

**Feature Branch**: `round8/specs` (spec folder `specs/1149-mg-1149-ne5-b-lineage-wire-receipts-instrument-errors`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1149 (allocated in 155f0642d from the engineering allocation draft, steer.md 844e3741f §6 "NE5'", slices
E3-E6; research table row B3; priority P1; batch S2). Scope as drafted: "E3 five-origin lineage check over the 1134
sidecar (unattributed notes counted, never trusted); E4 wire receipts; E5 instrument-error classes; E6 frozen version
hash. Research RP-198 rule text and planted cases are input artifacts, not a ledger edge (avoids a cycle)." Acceptance
as drafted: `ne5.lineage_receipts`: the 13 + 7 planted Q10 cases give the expected class; instrument-error classes per
arm reported; frozen hash recorded and a changed binary refused. Predecessors: MG-1148 (NE5' harness, endpoint hash,
SMF multiset), MG-1134 (FS-C records: tool-result log, window-outcome records, five-origin lineage sidecar). Research
input files on research/paper 430ab711d (input files only, not ledger edges):
`docs/lab/research-review-audit/agents-1210b/q9-q11/q10-rule-v2.md` (sha256 01ad3410…09cdf3) and `q10-cases-v2.md`
(sha256 fdf8cb3a…107263); F0 receipt row 10 in `docs/lab/research-review-audit/rp-200/f0-receipt-review.md`.

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: The drafted acceptance names "13 + 7" planted cases, but q10-cases-v2.md has 45 song rows; which set is the
  test? → A: All rows of q10-cases-v2.md (its 13 b85r6 rows and 7 R7 fixtures in 28 variant rows are the drafted
  "13 + 7"; the X rows, pilot and sensitivity dry runs are added). A later case file is a new frozen version.
- Q: Is the drafted "13 + 7" still the case count? → A: No; research answer (lead relay, research/paper b8eba8be9):
  keep all 45 song rows of q10-cases-v2.md (blob fdf8cb3a…107263); "13 + 7" was stale. The pilot and sensitivity dry
  runs and the X02 swap file are kept beside them.
- Q: Where do the expected values for the fixtures come from? → A: From one expectation file transcribed from
  q10-cases-v2.md that records the source file's sha256; the test refuses to run when the recorded sha256 differs from
  the case file's.
- Q: When is the frozen version record written, and can it be replaced? → A: Only by an explicit freeze step, separate
  from checking runs; it is never overwritten; a new binary or input file needs a new record file with its own name.
- Q: Who may see the per-arm class counts? → A: They are written only to the report file in the run's output folder;
  the console prints the verdict of the fixture test and the report path, never per-arm counts (Q sealing).
- Lead decision 2026-12-10 (reversible): exit codes follow the MG-1023 table: 0 success (`freeze` written, `q10` or
  `set` report written whatever Q10 is, `check` with no mismatch); 5 fail (`check` with one or more mismatches);
  7 every refusal of the refusal-code table; 2 usage; 1 only for an internal error. This replaces "non-zero".
- Lead decision 2026-12-10 (reversible): quiet windows follow the one machine-wide convention (MG-1145, MG-1152): the
  marker file `.claude/worktrees/build-tokens/quiet-window` in the main checkout, with protected roots listed in it or
  in the sibling `protected-roots.txt`. NE5' does not read it itself: its only automated run is the in-tree fixture
  test, which does not start while the marker exists, and its own `ne5.path.forbidden` refusal stays.

## User Scenarios & Testing *(mandatory)*

The users are the research lead, who decides Q10 (note lineage) and its cause class per initiated song from raw
records, and the oracle-independence reviewer (RT), who recomputes the planted cases before any PASS of F0 row 10.

### User Story 1 - Every exported note gets an origin from raw records, and the sidecar is checked, never trusted (Priority: P1)

NE5' rebuilds the song from raw records (accepted answers, delivered tool-result receipts, declared transforms, export
rules), assigns each exported note one of the five origins (`model_direct`, `model_selected_tool`,
`deterministic_expansion`, `native_autonomous`, `silent_fallback`) or the status `unattributed`, and then checks the
product's lineage sidecar against that rebuild. Unattributed notes are counted and reported; a sidecar claim is never
used to give a note an origin.

**Why this priority**: E3; q10-rule-v2 §2-§5; the product's sidecar is evidence to check, never authority.

**Independent Test**: on the planted case fixtures, the per-note origins and the Q10 value equal the expected values of
q10-cases-v2.md.

**Acceptance Scenarios**:

1. **Given** the control case (Q10-B01), **When** NE5' runs, **Then** every note is `model_direct`, the sidecar agrees
   and Q10 = 1.
2. **Given** a tool output re-emitted or named by id in the accepted answer (Q10-B06, B07), **Then** its notes are
   `model_selected_tool` and qualify.
3. **Given** a tool result from another song, the other arm, a stale revision or delivered after the accepted answer
   (Q10-R7-3a..3d), **Then** the note is `unattributed` and Q10 = 0.
4. **Given** a sidecar that matches the rebuild by tuple but names a wrong cause (Q10-R7-2b, R7-5c), a cyclic transform
   chain (R7-4c) or a missing parent (R7-4d), **Then** the sidecar check fails.

---

### User Story 2 - Wire receipts tie every accepted answer to the request record (Priority: P1)

For every request, NE5' reads the wire `result` record (request id, success, response sha256, stop reason, usage) and
checks that the accepted answer bytes it rebuilt from have the same sha256, that no record is missing, duplicated or
inconsistent, and that the run label (real or mock) and binary identity are true.

**Why this priority**: E4; q10-rule-v2 §3(a) and §4; a record that disagrees with the wire record decides the cause
class.

**Independent Test**: the planted record cases (Q10-B13, R7-3e, R7-6a..6h, X03, X05, X06) each give the expected record
failure.

**Acceptance Scenarios**:

1. **Given** answer bytes whose sha256 differs from the wire proof (R7-6h), **Then** the record check fails for that
   window.
2. **Given** a mock answer in a real-labelled run (R7-6g) or a false binary identity (R7-6f), **Then** the record check
   fails.
3. **Given** a missing wire `result` record (R7-6c, X03), **Then** the failure is recorded as a missing wire record.

---

### User Story 3 - Each failure gets one cause class, reported per arm (Priority: P1)

NE5' assigns each failed song one cause class in the rule's order (record check, rebuild, sidecar): model-caused,
instrument-caused or ambiguous, with precedence model > instrument > ambiguous, and records every other failure as a
flag. Its per-arm report counts initiated songs, each class and each flag, and the pilot no-go and instrument-excluded
sensitivity dry runs give the expected results.

**Why this priority**: E5; q10-rule-v2 §6-§8; a pilot song classed instrument-caused is a no-go of design v6.8 §12
G2(b).

**Independent Test**: `ne5.lineage_receipts`: every song row of q10-cases-v2.md gives its expected Q10, cause and
flags; the swapped-class file Q10-X02 makes the report show 2 mismatches and fail; dry runs Q10-P01..P05 and
Q10-S01..S04 give their expected outcomes.

**Acceptance Scenarios**:

1. **Given** the 45 song rows of q10-cases-v2.md, **When** NE5' classifies them, **Then** 45 of 45 match the expected
   Q10, cause and flags (none 9, model 19, instrument 15, ambiguous 2).
2. **Given** Q10-X04 (critique kept plus a truncated sidecar record elsewhere), **Then** the class is model-caused with
   an instrument flag.
3. **Given** the pilot dry runs Q10-P01 and Q10-P05, **Then** the report says no-go; for Q10-P02..P04 it says go on
   this criterion.
4. **Given** any set report file, **Then** class and flag counts are listed per arm in that file, and the console
   shows only the verdict and the report path.

---

### User Story 4 - The checker version is frozen and a changed binary is refused (Priority: P2)

NE5' records a frozen version hash (the MG-1148 endpoint identity hash plus the sha256 of the rule and case files it
was built against). A run with a different endpoint binary, or rule or case file, than the frozen record is refused
before any song is read.

**Why this priority**: E6; the Q10 rule and case hashes are lock-block fields of the study design; a checker that
silently changes would change the outcome.

**Independent Test**: after freezing, a run with the same binary passes the version check; a run with one byte changed
in the binary (or in the rule file) is refused with a named reason.

**Acceptance Scenarios**:

1. **Given** a frozen version record, **When** NE5' starts with the same binary and input files, **Then** it runs and
   every report names the frozen hash.
2. **Given** a binary that differs by one byte, **Then** NE5' refuses to run and names "changed binary".
3. **Given** a rule or case file whose sha256 differs from the frozen record, **Then** NE5' refuses and names the file.

### Edge Cases

- A song with no tool calls (P+ arm): only `model_direct` and `deterministic_expansion` can qualify; a
  `model_selected_tool` label in its sidecar fails the sidecar check (R7-5c).
- Two identical notes from distinct sources: kept with multiplicity; an export that drops or duplicates one fails as
  model-caused with the exporter flag (R7-1b, R7-1c).
- A superseded note with an explicit supersession record that is never exported: not a failure (R7-7a). An exported
  note whose sidecar record is superseded with no current record: instrument-caused (R7-7b).
- An initiated song with a missing export, result file or required log: Q10 = 0.
- Q sealing (design v6.9 §11): NE5' is never run on study core or extension cells before their last end record; this
  feature runs on planted fixtures and dev records only. Its reports carry no arm-level Q counts to operators.
- A quiet window is active: runs do not start; the frozen bin-root, the freeze worktree, the reserve-build binaries
  and the MidiGenesis-out run folders are never read or written.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: NE5' MUST rebuild each song from raw records only (accepted answer bytes with response sha256, delivered
  tool-result receipts, declared initial snapshot, wire `result` records, run labels, binary identity) and the declared
  whitelisted transforms, with its own reader, as q10-rule-v2 §4 states.
- **FR-002**: NE5' MUST assign each exported note one of the five origins or the status `unattributed` per q10-rule-v2
  §2, MUST count and report unattributed notes with their reason (no match, rejected or superseded draft,
  multiplicity exhausted, undeclared transform or answer construct, tool result from another song, the other arm, a
  stale revision or delivered after the accepted answer, missing or mismatched record), and MUST NOT take an origin
  from the sidecar.
- **FR-003**: NE5' MUST check the MG-1134 lineage sidecar against the rebuild per q10-rule-v2 §5 (same cause, same
  transform chain, multiplicity index, current record, binary identity and run label; cycles and missing parents fail).
- **FR-004**: NE5' MUST check every wire `result` record against the answer records (present, parseable, not
  duplicated, sha256-consistent) and MUST check the run label and binary identity, per q10-rule-v2 §3(a).
- **FR-005**: NE5' MUST compute Q10 per initiated song (q10-rule-v2 §3) and, for each failure, the cause class in the
  order of §6 with the precedence and flags of §7: a record failure is instrument-caused when the wire `result` record
  of the request is missing, when the wire record proves an intact accepted answer (successful, with a response
  sha256), or when a run label or binary identity is false, and ambiguous otherwise; a rebuild difference or a
  non-qualifying origin is model-caused; a sidecar failure (checked only for windows whose records and rebuild passed)
  is instrument-caused. Exported notes whose on tick lies in the declared tick range of a window with a record failure
  (every window when the run label or binary identity is false) are excluded from the rebuild comparison and from the
  origin check, so a record defect is never counted a second time as a model-caused difference. A song with failures in several windows or stages takes model if any model failure exists, else
  instrument if any, else ambiguous; every other failure is reported as a flag. Flags use one fixed vocabulary that
  maps each flag of q10-cases-v2.md to exactly one name (product defect, exporter, silent fallback, partial export,
  route configuration defect, instrument flag, ambiguous flag).
- **FR-006**: The report MUST list, per arm, the initiated songs and the counts of each cause class and each flag, and
  MUST give the pilot no-go result and the instrument-excluded sensitivity membership per q10-rule-v2 §8 (no-go iff a
  pilot song is classed instrument-caused; ambiguous songs and flags never cause a no-go; a main song is excluded from
  the instrument-excluded estimate iff its only failing check is Q10 with class instrument-caused or ambiguous); per-arm
  counts MUST appear only in the report file, never on the console.
- **FR-007**: `ne5.lineage_receipts` MUST run every song row, pilot dry run and sensitivity dry run of q10-cases-v2.md as
  fixtures and compare the result with the expected values from one expectation file that records the case file's
  sha256 (the test refuses when it differs); the swapped-class file (Q10-X02) MUST give 2 mismatches and
  a fail.
- **FR-008**: NE5' MUST write, only in an explicit freeze step and never over an existing record, a frozen version record (endpoint identity hash of MG-1148, sha256 of q10-rule-v2.md and
  q10-cases-v2.md) and MUST refuse to run, before any song is read, when the endpoint binary or either file differs
  from it, naming the cause (`ne5.version.changed_binary`, `ne5.version.changed_rule`, `ne5.version.changed_cases`); a
  second freeze to an existing record name MUST be refused.
- **FR-009**: NE5' MUST keep the independence of MG-1148 (no mg_core link, no product header; it extends the MG-1148
  endpoint so one identity hash covers both), make no network connection or provider call, never overwrite an existing
  report, and write byte-equal reports for byte-equal inputs and the same build.
- **FR-010**: NE5' runs MUST NOT start during a quiet window and MUST NOT read or write the frozen bin-root, the freeze
  worktree, the reserve-build binaries or the MidiGenesis-out run folders; it MUST NOT be run on study core or
  extension cells before their last end record. The program enforces the part it can see: it reads and writes only
  the paths it is given and refuses any input or output path with a component `MidiGenesis-out` or `r6-holdout`
  (`ne5.path.forbidden`); the quiet-window rule follows the machine-wide marker file
  `.claude/worktrees/build-tokens/quiet-window` (no run starts while it exists), the study-cell rule is an operating
  rule stated in the quickstart, and the feature's only automated run is the in-tree fixture test.
- **FR-011**: NE5' MUST refuse a song above its bounds (64 windows, 100 000 notes, transform depth 32) with the typed
  refusal `ne5.bounds`, never a crash or a partial report.

### Key Entities

- **Accepted answer**: the last answer of a window attempt that passed ingest and was merged (q10-rule-v2 §2).
- **Origin**: one of five origins or the status `unattributed`, per exported note.
- **Wire receipt**: the wire `result` record of a request and its consistency verdict.
- **Cause class**: model-caused, instrument-caused, ambiguous (or none when Q10 = 1), plus flags.
- **Frozen version record**: endpoint identity hash plus rule and case file hashes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 45 of 45 planted song rows give the expected Q10, cause class and flags.
- **SC-002**: The swapped-class file gives exactly 2 mismatches and a fail.
- **SC-003**: Pilot dry runs give no-go for 2 of 2 no-go rows and go for 3 of 3 go rows; sensitivity dry runs give 4 of
  4 expected memberships.
- **SC-004**: A one-byte change to the binary, rule file or case file is refused in 3 of 3 planted cases.
- **SC-005**: Every report lists class and flag counts per arm; MG-1148's tests pass unchanged.

## Assumptions

- Dependency: the sidecar fields, the tool-result receipt fields and the wire `result` record fields NE5' reads must be
  specified by MG-1134; this feature cannot be implemented before that field list is fixed. A name difference is
  handled by a read-only field map in the NE5' input contract; a field NE5' needs that MG-1134 lacks is raised to
  MG-1134 as a sidecar acceptance gap before implement starts, never guessed.
- The sidecar fields, tool-result log and window-outcome records come from MG-1134; the endpoint, its identity hash and
  the SMF multiset come from MG-1148.
- q10-rule-v2.md and q10-cases-v2.md are research input files (RP-198), read at the named hashes; a later version is a
  new frozen version record, never a silent update.
- The RT reviewer, not the writer, recomputes the expected values before any PASS of F0 row 10; this feature supplies the
  checker and its fixture report only.
- Tool replay on the pinned handler is a separate reproducibility check (MG-1147), not part of Q10.
