# Feature Specification: 42-entry crosswalk (MG-1015, F31-A)

**Feature Branch**: `round8/mg-1015-1017-crosswalk` (group G4; spec folder `specs/1015-mg-1015-42-entry-crosswalk`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: User description: "MG-1015 (Round 8, handle F31-A, group G4): 42-entry crosswalk. A data-only crosswalk (entry
catalog rows) for every one of the 42 registered Round 6 experiment entries, each row with purpose, disposition,
kept invariants, successor, historical refs, call provenance and research approval. Acceptance R8F31-AC01 (family
coverage) and R8F31-AC03 (call provenance). Start PRE, data only, no entry code changes."

Plan entry: `docs/lab/engineering/rounds/round8/round8-plan.md` MG-1015 (dependency none; draft predecessors: the
four-digit id chore, research disposition; shared files S8, first writer). Master plan: R8F31 section and the F31
acceptance references (`round8-master-plan.md` section 6). The F31 planning note (round8/plan-f27-f06 at 1d5843af1)
is folded into this spec; it is not copied anywhere permanent.

## Background

Round 6 registered 42 experiment entries. Each lives in three places: a step list under `scripts/experiments/eNN/`,
a native analysis in the evidence tool, and old and equivalence test harnesses. Round 8 keeps only the behaviour a
new corpus or study consumes and retires the rest, with research approving every row. Before anything retires, one
reviewed map is needed that says, for every registered id, what the entry was for, what happens to it, which
invariants survive, who carries them, where its history can still be read, and whether research has approved.
That map is this feature. It changes no entry code and no registration file; retirement itself is MG-1085 (F31-C,
after X06), and the invariant-only tests are MG-1016 (F31-B).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every registered entry has one reviewed crosswalk row (Priority: P1)

A research reviewer opens the crosswalk and finds exactly one row for each of the 42 registered entries, with the
entry's purpose, the proposed disposition, the invariants kept, the successor that carries them, the historical
references and the approval state. A check fails when the crosswalk and the registry disagree.

**Why this priority**: R8F31-AC01. Without full coverage no entry may retire, and later features (MG-1016, MG-1050,
MG-1082, MG-1085) read their scope from these rows.

**Independent Test**: Run the crosswalk check (CTest `evidence.r8_crosswalk`) on the repository: it reports 42 rows
matched to 42 registered ids and the disposition totals.

**Acceptance Scenarios**:

1. **Given** the registry lists 42 entries, **When** the crosswalk check runs on the committed crosswalk, **Then** it
   passes, names 42 matched ids and prints the totals per disposition and per approval state.
2. **Given** a planted crosswalk without the row for one registered id, **When** the check runs, **Then** it fails and
   names that id as missing.
3. **Given** a planted crosswalk with a row for an id the registry does not have, or two rows for one id, **When** the
   check runs, **Then** it fails and names the unknown or duplicate id.
4. **Given** a planted row with an empty purpose, successor or approval, or a disposition or approval value outside
   the allowed set, **When** the check runs, **Then** it fails and names the id and the field.
5. **Given** a planted row whose recorded frozen entry hash differs from the frozen registration, **When** the check
   runs, **Then** it fails and names the id and both hashes.

---

### User Story 2 - A missing or unapproved row blocks retirement (Priority: P1)

Before the retirement feature removes an entry, it asks the crosswalk whether that id may retire. The answer is yes
only when the id has a row, the row's disposition is retire, research has approved it, and its historical commit is
reachable.

**Why this priority**: R8F31-AC01 negative ("missing entry blocks retirement"). It is the guard MG-1085 uses.

**Independent Test**: Run the retirement query on planted crosswalks (CTest `evidence.r8_crosswalk_selftest`).

**Acceptance Scenarios**:

1. **Given** a planted crosswalk without the row for E09, **When** retirement of E09 is asked, **Then** the answer is
   refused with reason "no crosswalk row".
2. **Given** the committed crosswalk (every approval pending), **When** retirement of any retire-row id is asked,
   **Then** the answer is refused with reason "research approval pending".
3. **Given** a planted row with disposition retire, approval approved, a reviewer and a date, and a reachable
   historical commit, **When** retirement is asked, **Then** the answer is allowed.
4. **Given** the same planted row with a historical commit that the repository cannot resolve, **When** retirement is
   asked, **Then** the answer is refused with reason "historical commit not reachable".
5. **Given** a planted row with a disposition other than retire, **When** retirement is asked, **Then** it is refused
   with reason "disposition is not retire".

---

### User Story 3 - A recorded call whose program or configuration differs is refused (Priority: P2)

An analyst replays a recorded run of an entry that records studio calls (E17, E43 shape). The recorded call log
compares each expected call's program, configuration and arguments with the recorded listing. A call recorded with
the same program but a different configuration, or a different program, is reported as a difference at the exact
position and field; it is never accepted as a match.

**Why this priority**: R8F31-AC03. Call provenance is one of the invariants the master plan says must survive the
retirement; this feature proves it holds today with an independent hand-written case.

**Independent Test**: CTest `evidence.r8_call_provenance` on hand-written synthetic listings only (never a recorded
paid run, never the holdout).

**Acceptance Scenarios**:

1. **Given** an expected E17-shaped call list and a listing that differs only in the configuration of the second
   call, **When** the call-log difference is computed, **Then** it reports kind "changed" at position 1 with the
   expected and the recorded configuration.
2. **Given** an E43-shaped list and a listing that differs only in the program of the first call, **When** the
   difference is computed, **Then** it reports kind "changed" at position 0 naming both programs.
3. **Given** an E17-shaped list and a listing that differs only in the arguments of one call, **When** the
   difference is computed, **Then** it reports kind "changed" at that position.
4. **Given** a listing equal to the expected list, **When** the difference is computed, **Then** there is no
   difference.
5. **Given** a mutant of the comparison that ignores the configuration, **When** scenario 1 runs against it,
   **Then** the test fails (mutation caught; recorded once as feature evidence, the mutant is never committed).

### Edge Cases

- E43 and E63 read the sealed holdout: their rows say so (`holdout-input`), retire without a run, and nothing in this
  feature reads, lists or hashes the holdout.
- E26 and E39 depend on many other entries: their rows record the dependency so a retirement of a dependency is
  visible.
- E41: the row (and the later retirement of its entry code by MG-1085) belongs here; the metric relations it checks
  belong to F13. The row's successor names F13 and its notes say the row closes only when every relation has an F13
  test or a research reason to drop it.
- Research-decides rows (E47, E48, E50) carry disposition `research-decides`; the retirement query refuses them
  with "disposition is not retire" until research sets a disposition.
- A shallow clone or a checkout without Git: the coverage check still runs; the commit reachability part reports
  "not verified" instead of failing, and the retirement query refuses with "historical commit not reachable".
- Line endings: the crosswalk is read the same with LF or CRLF.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The repository MUST hold one crosswalk data file with exactly one row per registered Round 6 entry id
  (the 42 ids of `scripts/experiments/evidence_registry.json`), built from repository files only.
- **FR-002**: Each row MUST carry: entry id; purpose (one line); registering MG feature and R6 id (as in the
  registry); frozen entry sha256 (as in `scripts/experiments/frozen.json`); input class (`dev-inputs` or
  `holdout-input`); dependencies on other entries (from the registry, joined with ",", or `none`); call provenance (the registry's
  studio steps joined with " | ", or `none`); proposed disposition; kept invariants; successor; historical commit;
  approval; reviewer; approval date; notes.
- **FR-003**: Disposition MUST be one of `kit-operation`, `invariant-tests`, `retire`, `research-decides`. The
  committed proposals are the planning defaults: 6 kit-operation (E03, E07, E26, E32, E59, E65), 18 invariant-tests
  (E01, E04, E05, E06, E08, E14, E15, E17, E34, E35, E36, E41, E42, E49, E51, E52, E60, E64), 15 retire (E02, E09,
  E10, E11, E13, E29, E31, E39, E43, E44, E46, E56, E57, E58, E63) and 3 research-decides (E47, E48, E50).
- **FR-004**: Approval MUST be one of `pending`, `approved`, `rejected`. This feature commits every row as `pending`
  with empty reviewer and date; only research changes approval. An `approved` or `rejected` row MUST name a reviewer
  and a date (YYYY-MM-DD).
- **FR-005**: Successor MUST be non-empty: the Round 8 handle or MG id that carries the kept behaviour (for example
  F46 kit, MG-1016 for invariant tests, F13 for E41's relations, F34 for E51/E52), and for retire rows the retiring
  feature MG-1085 with the historical commit as the reference.
- **FR-006**: The historical commit MUST be the MG-769 frozen commit `3190b5597e03c27e7654af6060f7b9c455e4675c` for
  every row (the commit the evidence build was frozen on; the registration files are unchanged between it and the
  Round 8 base, so every entry's frozen step list, native analysis and harnesses are reachable there together),
  recorded in full (40 hex digits).
- **FR-007**: A crosswalk check (CTest `evidence.r8_crosswalk`) MUST fail, naming id and field, on: a registered id
  without a row; a row for an unregistered id; a duplicate row; an empty required field; a disposition or approval
  outside the allowed sets; approved/rejected without reviewer or date; a frozen hash, MG feature, R6 id,
  dependency list or call provenance that differs from the registration files; a field with a forbidden character
  (FR-015). It MUST print the totals per disposition and approval.
- **FR-008**: The check MUST verify that every row's historical commit resolves in the repository when Git history
  is available, failing on an unresolvable commit, and report "not verified" (not a failure) when Git history is not
  available: no Git executable, the root is not a Git work tree, or the repository is shallow.
- **FR-009**: A retirement query for one id MUST allow retirement only when the row exists, its disposition is
  `retire`, its approval is `approved` with reviewer and date, and its historical commit resolves; otherwise it MUST
  refuse with exactly one named reason, the first that applies in this order: "no crosswalk row", "disposition is
  not retire", "approval rejected", "research approval pending", "historical commit not reachable".
- **FR-010**: A self-test (CTest `evidence.r8_crosswalk_selftest`) MUST run the check and the query on planted
  crosswalks derived at test time from the committed one, covering every failure of FR-007 and every reason of
  FR-009, plus one allowed case.
- **FR-011**: A call-provenance test (CTest `evidence.r8_call_provenance`) MUST exercise the evidence tool's recorded
  call-log difference with hand-written E17- and E43-shaped synthetic call lists: configuration-only change, program
  -only change, argument-only change and an equal list; expected outcomes are written by hand, not computed by the
  product.
- **FR-012**: The mutation of FR-011 (comparison ignoring configuration) MUST be shown to fail the test once, and the
  run recorded as feature evidence under the spec folder; the mutant is not committed.
- **FR-013**: The feature MUST NOT change entry code (`tools/evidence/entries/*.cpp`), `scripts/experiments/**`,
  `frozen.json`, `evidence_registry.json`, the ledger (other than bind/record through `mg_ledger` on the branch) or
  any registration path; no registered run, provider call, `real_validation` or read of `out/`.
- **FR-014**: The checks MUST run offline, be Qt-free, and use only C++ and CMake tooling.
- **FR-015**: No crosswalk field may contain a tab, a semicolon or a square bracket (they break plain-text tools and
  list handling); the check names the id and field that does.

### Key Entities

- **Crosswalk row**: one registered entry's disposition record (fields of FR-002).
- **Registration files**: `scripts/experiments/evidence_registry.json` (ids, feature, R6 id, dependencies, studio
  steps) and `scripts/experiments/frozen.json` (entry hashes); read-only inputs.
- **Retirement answer**: allowed, or refused with one reason (FR-009).
- **Call record**: {program, config, argv} as compared by the recorded call-log difference.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 42 of 42 registered ids have exactly one row; the check passes on the committed crosswalk (AC01).
- **SC-002**: Every planted coverage or field defect of FR-007 (at least 9 planted cases) is detected and named; 0
  planted defects pass (AC01 negative).
- **SC-003**: Retirement is refused for 42 of 42 ids on the committed crosswalk (all approvals pending), and each of
  the 5 refusal reasons plus the allowed case is shown on a planted crosswalk (AC01 negative).
- **SC-004**: 4 of 4 hand-written (config-only, program-only, argv-only, equal) call-provenance cases give the hand-written outcome, and the configuration-blind
  mutant fails at least 1 case (AC03).
- **SC-005**: 0 changes to entry code, registration files, `scripts/experiments/**` or `out/` in the feature's diff.

## Assumptions

- The planning defaults of FR-003 are proposals; research may change any disposition later by editing the row and
  setting approval, without a new MG id (data change). Totals are not targets.
- The crosswalk lives with the entry tests (the S8 entry-catalog area) as a plain tab-separated text file so a
  reviewer can read and diff it.
- Call provenance is taken from the registry's studio steps: entries with no registered studio step record `none`.
- Input class uses only repository facts: E43 and E63 are `holdout-input` (their step lists read the sealed holdout
  songs); every other row is `dev-inputs`. Actual RC1 run outcomes are not read (they live outside the repository);
  Round 8 never runs a holdout-input entry, so both retire without a run.
- The F31 planning note is folded here; it stays only on round8/plan-f27-f06 and is never copied to permanent docs.

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is the recommended reversible default (lead decision, recorded here).

- Q: Where does the crosswalk file live so it stays in the S8 entry-catalog area without touching entry code or
  registration files? → A: `tests/evidence/entries/crosswalk/entries.tsv`, beside its check and self-test (a new
  folder; MG-1016 owns `tests/evidence/entries/m*`, so the folders stay disjoint).
- Q: What exactly is the call-provenance column, and how is it checked? → A: the registry's `studio_steps` of the
  entry joined with " | " in registry order, or `none` when the list is empty; the check requires equality with the
  registry (10 entries record studio calls: E04, E07, E11, E13, E17, E31, E32, E43, E47, E51).
- Q: Does the call-provenance test drive the evidence tool's command line or the comparison itself? → A: the
  comparison itself (the recorded call-log difference shared by `run step call-log`), linked from the evidence
  library in a small Qt-free test program; no run folder, no studio, no recorded run is needed.
- Q: When research later approves, rejects or changes a row, is that a new MG id? → A: No. It is a data edit of the
  row (approval, reviewer, date, disposition) checked by the same CTest; retirement still happens only in MG-1085.
- Q: Which fields must match the registration files exactly? → A: MG feature, R6 id, dependency list (joined with
  ",", or `none`), call provenance and frozen entry sha256; purpose, invariants, successor and notes are reviewed
  text and only need to be non-empty (notes may be `-`).
