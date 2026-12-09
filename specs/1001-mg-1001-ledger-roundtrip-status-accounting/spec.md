# Feature Specification: Ledger roundtrip, stale concurrent allocation refusal, status accounting

**Feature Branch**: `round8/mg-1000-1004-governance` (group G1; spec folder `specs/1001-mg-1001-ledger-roundtrip-status-accounting`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1001 (Round 8, handle R8F01 part b, group G1). Plan entry in `docs/lab/engineering/rounds/round8/round8-plan.md`;
master plan §6 R8F01, acceptance R8F01-AC01, R8F01-AC05, R8F01-AC06 (AC02 belongs to the four-digit chore). Folded
in: the research QA notes on the four-digit chore (`docs/lab/engineering/rounds/round8/planning/four-digit-chore-notes.md`,
items a and b); the research QA of round8/integ c4b46f8aa relayed by the lead (round6_migration baseline split, Round 6
evidence row footnote, later-id ordering refusal with a planted 1004-before-1005 case); the 17 later-id predecessors of
round8-plan.md that the validator cannot express. Planning note `F01-authority-integration-hygiene.md` §5.

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is a documented reversible lead default.

- Q: Should the 17 later-id predecessors be allowed as prose only, or encoded so the tools enforce them? → A: Encoded,
  in MG-1001 (not MG-1004): the tools read them from the feature's scope text, which the plan entries already carry
  verbatim; no new ledger field and no ledger rewrite, so the 102 allocated records stay as they are.
- Q: How does a writer name the ledger hash it planned against? → A: The environment variable
  `MG_LEDGER_EXPECT_SHA256` (one rule for every writing command, no new option on each); the hash is the SHA-256 of the
  ledger file bytes (`cmake -E sha256sum`). The load-to-save change check runs always.
- Q: Should a round7 block be added for the evidence page? → A: No. The lead's QA item 2 replaces it with the Round 6
  row note; no round7 ledger block now.
- Q: Does `premerge check` also report ordinary (earlier-id) predecessors that have not passed? → A: No. Ordinary
  predecessors stay enforced at record by the existing validator rule; premerge adds only the later-id ordering
  finding, so existing premerge outputs do not change.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Old ledgers survive a load and save unchanged (Priority: P1)

The ledger engineer needs proof that the ledger tool reads an old ledger (pass, blocked and pending records, an amended
feature with its notes, predecessor edges) and writes it back with every status, id, evidence entry and edge intact,
and that an unknown state or a dangling predecessor is refused with the feature id.

**Why this priority**: R8F01-AC01. Every Round 8 tool change rewrites the ledger; silent loss would corrupt the
historical record.

**Independent Test**: `governance.r8_ledger_roundtrip` runs the tool's roundtrip on a committed old-ledger fixture,
compares bytes and a canonical digest, and compares ids, states, evidence and predecessors with an independent reader;
planted fixtures with an unknown state and a dangling predecessor are refused naming the id.

**Acceptance Scenarios**:

1. **Given** the old-ledger fixture, **When** it is loaded and written back, **Then** the output is byte-identical and
   the independent comparison of every record's id, state, evidence and predecessors finds no difference.
2. **Given** a fixture record with state `retired_maybe`, **When** the ledger is validated, **Then** the run fails with
   a line naming that record's id and `invalid state`.
3. **Given** a fixture record whose predecessor id is not in the ledger, **When** validated, **Then** the run fails with
   a line naming the record and the unknown predecessor.

---

### User Story 2 - A stale concurrent allocation is refused (Priority: P1)

Two worktrees plan a ledger write (an allocation or a record) from the same prior ledger. The first lands. The second
must detect that the ledger it planned against is stale and refuse before writing anything, so it reconciles (reloads
and retries) instead of producing a duplicate id or dropping the other writer's records.

**Why this priority**: R8F01-AC05; Round 8 runs 6 to 8 agents with branch-local ledgers.

**Independent Test**: `governance.r8_ledger_stale` copies a fixture ledger, takes its SHA-256, lands a first write,
then runs a second write that names the old SHA-256: it is refused with `stale ledger` and the file is unchanged; the
retry with the current SHA-256 succeeds and the first writer's change is still present.

**Acceptance Scenarios**:

1. **Given** a writer that names the SHA-256 the ledger had when it planned, **When** the ledger still has that hash,
   **Then** the write succeeds.
2. **Given** another write landed in between, **When** the second writer names the old hash, **Then** it exits 1 with
   `stale ledger: expected <old>, found <new>; reload and retry`, and the ledger bytes are unchanged.
3. **Given** the ledger file changes between the tool's own load and its save, **When** the tool saves, **Then** it
   refuses the same way, whether or not a hash was named.
4. **Given** the refused writer reloads and retries, **Then** no id is duplicated and the other writer's record is kept.

---

### User Story 3 - Status accounting distinguishes original pass, successor and retirement (Priority: P2)

The PM reads the evidence report to see which features passed originally, which were superseded by a successor (and
that successor's own state) and which were retired with a reason, without obsolete work ever being reported as newly
passed. The report also says plainly that Round 7 is counted in the Round 6 row.

**Why this priority**: R8F01-AC06 and the research QA item 2.

**Independent Test**: `governance.r8_status_accounting` generates the evidence report from a fixture with a passed
historical feature, a superseded feature with a successor, a blocked feature and a retired feature, and compares it
with an expected snapshot; a planted `set <retired id> pass` is refused.

**Acceptance Scenarios**:

1. **Given** a feature with `successor: MG-x`, **When** the report is generated, **Then** its status accounting row shows
   the feature's own state (for example `pass (original)`) and the successor id with the successor's state.
2. **Given** a feature with `retired: "<reason>"`, **Then** its row shows `retired` with the reason, and the summary
   counts it under `features retired` and not under any newly passed count.
3. **Given** a retired feature, **When** someone sets it to `pass`, **Then** the tool refuses
   (`retired features are never newly passed`).
4. **Given** a successor that is unknown or the feature itself, **When** validated, **Then** the run fails naming the id.
5. **Given** a ledger with a round6 block and no round7 block, **When** the report is generated, **Then** a note under the
   rounds table says: "Round 7 ran as the Round 6 amendment round7pre1206 and has no ledger round block; its ids are
   counted in this row" for the Round 6 row.

---

### User Story 4 - Later-id ordering is enforced whatever the id order (Priority: P1)

Seventeen Round 8 entries name a predecessor with a later id (for example MG-1004 after MG-1005). The validator refuses
a later id on the Dependency line, so the plan keeps them in the entry scope under "Later-id ordering". The tools must
still refuse to record or merge-check a feature before each such named predecessor has passed.

**Why this priority**: research QA item 3; without it the ordering is prose only.

**Independent Test**: `governance.r8_later_id_ordering`: a fixture where MG-1004's scope names MG-1005 under
"Later-id ordering" and MG-1005 is pending; `set MG-1004 pass` is refused naming MG-1005; the premerge check for
`--feature MG-1004` reports an `ORDER` finding; after MG-1005 passes, both are accepted. An ordering cycle and an
unknown ordering id are refused by validate.

**Acceptance Scenarios**:

1. **Given** MG-1004 names MG-1005 under later-id ordering and MG-1005 is not pass, **When** MG-1004 is set to pass,
   **Then** the tool refuses with `MG-1004: pass before later-id ordering predecessor MG-1005 passed`.
2. **Given** the same, **When** `premerge check --feature MG-1004` runs, **Then** it reports
   `ORDER MG-1004 MG-1005 (later-id ordering predecessor not passed)` and exits 1.
3. **Given** MG-1005 has passed, **Then** both are accepted.
4. **Given** an ordering id that is not in the ledger, or A ordered after B while B lists A as a predecessor, **When**
   validated, **Then** the run fails naming the ids.

---

### User Story 5 - Round 6 audit keeps the baseline split honest (Priority: P2)

The Round 6 migration audit truncates the ledger at `round8.baseline_count`. It must also prove the split itself: every
record before that count has an id up to MG-993, every record from it on has an id of MG-1000 or more, and the count
equals the number of ids up to MG-993.

**Why this priority**: research QA item 1; the self-test filtered by id while the audit cut by count.

**Independent Test**: new planted cases in the existing `governance.round6_migration` self-test: a below-1000 record
after the baseline is refused; a wrong baseline_count is refused; the correct split passes.

**Acceptance Scenarios**:

1. **Given** a ledger whose round8 block says baseline_count N and records 1..N are MG-001..MG-993 followed by MG-1000+,
   **Then** the audit reports no split problem.
2. **Given** a record MG-0xx (below 1000) placed after the baseline count, **Then** the audit fails naming it.
3. **Given** baseline_count off by one, **Then** the audit fails with `round8 baseline_count`.

### Edge Cases

- The expected hash is given in upper case: compared case-insensitively.
- The ledger has CRLF line ends: the hash is over the file bytes as they are on disk.
- A read-only command (validate, summary, evidence) ignores the expected hash (nothing is written).
- Later-id ordering text lists two ids (`MG-1005, MG-1006`): both are enforced.
- A feature with a later-id ordering predecessor and a `divergence` note: the refusal still applies (ordering is not a
  skipped-dependency case; the lead resolves it by passing the predecessor or changing the plan).
- `bind` (Spec Kit start) is not refused: the owner's pipelined Spec Kit rule (schedule rule 2) lets a successor run
  specify..tasks before its predecessor passes; the refusal is at record (set pass) and at premerge.
- A soft later-id ordering predecessor that already depends on the feature (MG-1043 / MG-1078 in the live plan) is not
  enforced and is not a cycle (FR-016); a hard one in the same position is a cycle error.
- Non-canonical ids (`MG-0042`, `MG-10000`) are never treated as ids by the ledger helpers.
- `MG_LEDGER_EXPECT_SHA256` is set but is not 64 hexadecimal characters: every write is refused with
  `stale ledger: MG_LEDGER_EXPECT_SHA256 is not a SHA-256`, exit 1, file unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A committed old-ledger fixture (pass, blocked and pending records, an amended feature with its amendment
  note, predecessor edges, evidence lists) MUST roundtrip byte-identically through `mg_ledger roundtrip`, and an
  independent reader (not the ledger tool's code) MUST find every id, state, evidence entry and predecessor unchanged;
  the test prints the canonical SHA-256 of the fixture.
- **FR-002**: Validation of a fixture with an unknown state or a dangling predecessor MUST fail with the feature id.
- **FR-003**: Every ledger write MUST refuse when the ledger file changed between the tool's load and its save, and
  when `MG_LEDGER_EXPECT_SHA256` is set and differs from the SHA-256 of the ledger bytes on disk; the refusal leaves the
  file unchanged and prints `stale ledger: expected <hash>, found <hash>; reload and retry` (exit 1).
- **FR-004**: The ledger MAY carry per feature `successor` (a canonical MG id of another ledger feature) and `retired`
  (a non-empty reason). Validation MUST refuse a successor that is unknown or equal to the feature, and an empty
  `retired` reason.
- **FR-005**: `set ID pass` MUST refuse a feature that carries `retired` and is not already `pass` (an original pass
  stays as recorded).
- **FR-006**: The evidence report MUST include a status accounting table (id, own state labelled `original`,
  successor and its state, retirement reason) for every feature with `successor` or `retired`, and summary rows
  `features superseded` and `features retired`; retired features are never counted as newly passed.
- **FR-007**: The evidence report MUST print, under the rounds table, the Round 6 row note: "Round 7 ran as the Round 6
  amendment round7pre1206 and has no ledger round block; its ids are counted in this row", when the ledger has a round6
  block and no round7 block. No round7 ledger block is added.
- **FR-008**: The ledger tools MUST read later-id ordering predecessors from a feature's scope text
  (`Later-id ordering (kept out of the Dependency line): MG-a[, MG-b]`). Validation MUST refuse an ordering id that is
  unknown, equal to the feature, or part of a cycle with the predecessor edges; and a `pass` feature whose ordering
  predecessor is not `pass`.
- **FR-016**: An ordering predecessor marked soft in the entry (`MG-x (soft: ...)` among the draft predecessors) is
  enforced like any other, except when that predecessor already waits on the feature through its own predecessors or
  enforced ordering: such a soft edge is not enforced (it would deadlock both features) and is not a cycle error. The
  live plan has one such edge (MG-1043 soft-after MG-1078, while MG-1078 depends on MG-1043); it is reported to the
  lead as a plan question, not changed here.
- **FR-009**: `premerge check` MUST report `ORDER <id> <pred> (later-id ordering predecessor not passed)` for every
  `--feature` id with an ordering predecessor that is not pass.
- **FR-010**: The Round 6 migration audit MUST check the round8 split (records before baseline_count have ids <= MG-993,
  records from it on have ids >= MG-1000, baseline_count equals the number of ids <= MG-993), with planted self-test
  cases for a below-1000 record after the baseline and a wrong count.
- **FR-011**: The ledger id helpers MUST use the canonical id form of the shared id header: the round tool's MG id test
  (used when keeping a predecessor below the round's first id), the feature-number helper and the at-least-three-digit
  test of the allocation code; non-canonical spellings (leading zero, five or more digits) are not ids.
- **FR-012**: Tests: `governance.r8_ledger_roundtrip`, `governance.r8_ledger_stale`, `governance.r8_status_accounting`,
  `governance.r8_later_id_ordering`, the new `governance.round6_migration` self-test cases and new id cases in
  `governance.r8_mgid_unit`. All run on fixtures in a temporary folder; the repository ledger is never written by a test.
- **FR-013**: The generated reports (`feature-evidence.md`, owner review) MUST be regenerated in the same change so
  their freshness checks pass.
- **FR-014**: Evidence of each test is its CTest log, which passes only on the driver's final line
  (`<driver>.cmake: all N cases ok`); each case prints `ok <name>` or `FAIL <name>` with the tool output. No provider,
  consent, privacy or resend path is touched (ledger files only), and no credential is read.
- **FR-015**: Unchanged ledgers keep their byte-identical writer form and every existing expected-output case set stays
  green: new report text appears only when a feature carries `successor` or `retired`, or for the Round 6 row note.

### Key Entities

- **Ledger feature**: id, state, predecessors, scope (holding later-id ordering text), evidence, notes; new optional
  `successor` and `retired`.
- **Expected ledger hash**: SHA-256 of the ledger bytes a writer planned against.
- **Round8 block**: baseline_count, first_id, reserved_ids.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The old-ledger fixture roundtrips with 0 byte differences and 0 semantic differences.
- **SC-002**: 100% of stale writes in the test are refused with the file unchanged; 0 duplicate ids after the retry.
- **SC-003**: The status accounting snapshot lists each planted feature with the expected label; the retired feature's
  `set pass` is refused.
- **SC-004**: All 17 later-id ordering entries of round8-plan.md parse to their named ids (count checked by the test
  against the live plan), the live ledger validates with them enforced (16 enforced, 1 soft not enforced),
  and the planted 1004-before-1005 case is refused at record and at premerge.
- **SC-005**: The two planted round8 split cases fail and the correct split passes.

## Assumptions

- tools/ledger write order S2 (allocation-draft §3): chore -> MG-1001 -> MG-1003 -> MG-1086.
- Branch base round8/integ c4b46f8aa (four-digit chore merged, 102 Round 8 records pending).
- `bind` stays unblocked by ordering (owner schedule rule 2, pipelined Spec Kit); recorded as a reversible default.
- The `successor` and `retired` fields are set by a later lead or owner action (no command is added to write them in
  this feature); tests write them in fixtures only.
- The four known failures on round8/integ (governance.r6_ledger_lint, governance.r6_spec_frozen_at_gate,
  governance.round6_migration live part, governance.temp_leak) are not caused by this feature.
