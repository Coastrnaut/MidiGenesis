# Feature Specification: One consolidated backlog (allocate stops writing round manifests)

**Feature Branch**: `chore/mg-ledger-batch-amend` (shared with the batch ledger edits chore, lead brief 2026-12-12)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-3434, owner decision 2026-12-12 via the PM ("Commit now, retire after"): one consolidated backlog, no
round copy. Ledger acceptance AC-1..AC-4 (below as FR/SC). Lead design decision recorded in the brief: Round 8 closes
at MG-1286; a top-level `backlog` block in the ledger declares the backlog records.

## Clarifications

### Session 2026-12-12

(Autonomous run: each answer is a documented lead default, reversible.)

- Q: What happens to the `--manifest` option of `mg_ledger allocate` once allocate writes no manifest? → A: It is
  removed; passing it is a usage error (exit 2), so no caller believes a manifest was written.
- Q: Does the evidence page's rounds table get a row for the backlog records? → A: No; the Round 8 row ends at
  MG-1286 and the backlog's report is the generated backlog page (`mg_ledger backlog --write`).
- Q: What does allocate do when the ledger's backlog block is malformed (count not an integer, first_id not an id)? →
  A: It refuses with nothing written, naming the block; validate reports the same problem.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Allocating a backlog id leaves the round records alone (Priority: P1)

The lead allocates new backlog ids (one at a time or as a batch). Each new id is written to the ledger and to the
consolidated backlog (the backlog plan and the generated backlog page) and nowhere else. No round append manifest
changes, so the round history stays as it was recorded.

**Why this priority**: the full review adds about 2,000 ids; every one of them today also rewrites the Round 8 append
manifest, which then claims ids that were never part of Round 8.

**Independent Test**: on copies of the ledger, plan and manifests, allocate one id and a batch of ids; every round
manifest (rounds 4, 5, 6 and 8) is byte-unchanged and the ledger still validates.

**Acceptance Scenarios**:

1. **Given** copies of the ledger, plan and the Round 4, 5, 6 and 8 manifests, **When** `mg_ledger allocate --apply`
   runs for one entry, **Then** the new id is in the ledger and the backlog plan, the ledger's backlog count rises by
   one, and all four manifests are byte-unchanged.
2. **Given** the same copies, **When** `mg_ledger allocate --from-tsv FILE --apply` runs for five rows, **Then** the
   result is byte-identical to five single allocates and all four manifests are byte-unchanged.
3. **Given** a ledger with no backlog block yet, **When** the first id is allocated, **Then** the backlog block is
   created with that id as its first id and a count of one.

---

### User Story 2 - The Round 8 manifest names only real Round 8 ids (Priority: P1)

A reader of `docs/lab/engineering/rounds/round8/ledger-append.json` sees exactly the Round 8 ids MG-1000..MG-1286
(287 records), and the ledger's Round 8 block declares the same 287 records.

**Why this priority**: the manifest is a round record; ids allocated for the full review (MG-1287 onwards) are not
Round 8 work.

**Independent Test**: read the manifest and the ledger's Round 8 block; `mg_ledger extend --round 8
--check-manifest` passes on the repository.

**Acceptance Scenarios**:

1. **Given** the repository after this change, **When** the Round 8 manifest is read, **Then** it lists exactly
   MG-1000..MG-1286 in order (287 records) with new_count 287, and the 287 records are byte-equal to the first 287
   records of the manifest before the change.
2. **Given** the repository, **When** `mg_ledger extend --round 8 --check-manifest` runs, **Then** it passes; the
   Round 8 range ends at MG-1286 whatever later ids the plans hold.
3. **Given** the repository, **When** `mg_ledger validate` runs, **Then** it reports "ledger valid": the declared
   total is the round total plus the backlog count.

---

### User Story 3 - Status pages count Round 8 and the backlog apart (Priority: P2)

The README status paragraph, the owner review and the evidence page give the Round 8 count (287) and the backlog
count separately, and their CTest checks pass.

**Independent Test**: `governance.r6_readme_status`, `governance.owner_review` and the evidence staleness check pass
after the generated pages are rewritten.

**Acceptance Scenarios**:

1. **Given** a ledger with a backlog block, **When** the readme-status check runs, **Then** it expects "287 Round 8"
   and "<count> backlog" in the Status section and the total record count, and fails (RS5) when either is missing or
   stale.
2. **Given** a ledger without a backlog block, **When** the readme-status check runs, **Then** it behaves exactly as
   before (the last round counts every record after its baseline).

### Edge Cases

- A ledger with no backlog block (old fixtures, the planted test ledgers): allocate creates the block on first use;
  validate and the reports behave exactly as before.
- A malformed backlog block (count not an integer, first_id not a canonical id): validate reports it; allocate
  refuses with nothing written, naming the block.
- Ids MG-994..MG-999 stay reserved and are never allocated.
- An allocation refused for any reason writes nothing (unchanged rule).
- The historical Round 4, 5 and 6 manifests are never read for writing and stay byte-unchanged.

- Two allocations at once: the second waits for the first, then allocates the next ids.
- A run killed while it holds the lock: the next run gets the lock at once.
- A failed ledger save after the plan was written: the plan gets its old bytes back.
- A program that does not use the lock (an older mg_ledger, a git checkout) writes the file while this run tries to
  replace it: that program's text stays and this run refuses.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_ledger allocate --apply` and `mg_ledger allocate --from-tsv --apply` MUST write new ids only to
  `.autonomy/ledger.json` (the new records and the backlog block) and `docs/lab/engineering/backlog/plan.md` (or the
  MG_PLAN_PATH plan) and no other file; they MUST NOT write any round append manifest and MUST NOT change any `roundN` block of the ledger. The generated
  `docs/lab/engineering/backlog/backlog.md` is refreshed by `mg_ledger backlog --write` as before.
- **FR-002**: The ledger MUST carry a top-level `backlog` block with `first_id` (the first backlog id, MG-1287),
  `count` (the number of backlog records), `plan` (`docs/lab/engineering/backlog/plan.md`) and `note` (the owner
  decision it records); allocate raises
  `count` by the number of ids it writes and creates the block when it is absent.
- **FR-003**: The validator's declared record total MUST be max over the round blocks of (baseline_count +
  new_count), as today, plus backlog.count, so a ledger with
  the backlog block validates with the same feature-id order rule as before.
- **FR-004**: `docs/lab/engineering/rounds/round8/ledger-append.json` MUST hold exactly MG-1000..MG-1286 (287
  records, the first 287 records it held before, byte-equal), with `new_count` 287 and `cumulative_count` 1280; the
  ledger's `round8` block MUST declare `new_count` 287 with its scope note restated for 287 records.
- **FR-005**: `mg_ledger extend --round 8` (dry run, `--check-manifest`, `--write-manifest`) MUST treat Round 8 as
  closed at MG-1286; later plan entries are backlog entries.
- **FR-006**: The Round 4, 5 and 6 manifests MUST stay byte-unchanged.
- **FR-007**: The readme-status check (`governance.r6_readme_status`) MUST, when the ledger has a backlog block,
  exclude the backlog records from the last round's count and require the Status section to contain the exact text
  "<count> backlog" (for example "2172 backlog"); without a backlog block it behaves as before. The README status
  paragraph MUST contain "287 Round 8" and "<count> backlog".
- **FR-008**: The generated owner review, evidence page and backlog page MUST be regenerated from the changed ledger
  so `governance.owner_review` and the other staleness checks pass.
- **FR-010**: `mg_ledger allocate` MUST reject the `--manifest` option as a usage error (exit 2), single and batch.
- **FR-011**: The evidence page's rounds table MUST end the Round 8 row at MG-1286 and add no backlog row.
- **FR-009**: A CTest case MUST fail if any round manifest (4, 5, 6 or 8) changes when allocate runs, single or batch:
  `governance.r8_ledger_backlog` (single) and `governance.ledger_batch` (batch).
- **FR-012**: Allocate MUST read the plan again just before writing it; when another run changed it, allocate refuses
  (exit 1) with nothing written and leaves that run's plan bytes in place.
- **FR-013**: `mg_ledger validate` MUST report a backlog `first_id` that is not the first plan id after the records the
  round blocks declare.
- **FR-014**: The `--from-tsv` commands MUST refuse a file that is not valid UTF-8 (exit 2), naming the line, with
  nothing written; the `amend-acceptance` dry run MUST run the same validator as `--apply`.
- **FR-015**: Every command that writes the ledger MUST hold one exclusive lock per ledger file from before its load
  until it ends. The system releases the lock when the process ends, also after a crash. A run that finds the lock taken
  waits up to 10 minutes, then fails with nothing written. When the system cannot create the lock at all, the run MUST say
  so at once and write nothing. Two runs at once MUST both land or the later one MUST fail;
  no record may be lost silently.
- **FR-016**: The ledger and the plan MUST be written to a new temporary file with a name of its own per process and put
  in place in one step, so a crash leaves the old or the new file, never a part. Windows can refuse that step
  while another program has the file open, so it is tried again for about two seconds. Just before every attempt the
  ledger's hash, or the plan's text, MUST be compared again with what this run read; a change by any other program is
  kept and the run refuses. Putting the plan back after a failed ledger save uses the same step.
- **FR-017**: When a plan entry from the first backlog id on has no ledger record (a run ended between the plan and the
  ledger, or a merge dropped the records), `mg_ledger validate` and `mg_ledger allocate` MUST first take the lock and read
  both files again, because the state also shows while another run allocates. When it stays, they MUST report "plan ids
  without a ledger record", the ids and the repair in this order: run validate again; look for a commit that has the
  records and restore them; delete the plan entries only when no commit has them. Allocate MUST write nothing.
- **FR-018**: The dry runs of `allocate` (one entry or a batch) and `note` MUST run the same validator as `--apply`.
- **FR-019**: The test-only environment switches MUST be refused (exit 1, nothing written) unless the folder of the file
  they act on holds the marker file `mg_ledger_test_copy`. The repository holds no such file.
- **FR-020**: A run that uses the fixed test time `MG_LEDGER_NOW` MUST print one warning with that time on stderr.

### Key Entities

- **Backlog block**: top-level ledger object `backlog` {first_id, count, plan}; declares the records after the last
  round.
- **Round 8 block / manifest**: the closed Round 8 record, MG-1000..MG-1286, 287 records.
- **Backlog plan**: `docs/lab/engineering/backlog/plan.md`, where allocate appends plan entries (unchanged).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: After any number of allocations (single or batch), the SHA-256 of each round manifest (4, 5, 6, 8) is
  unchanged (checked by CTest `governance.r8_ledger_backlog` and `governance.ledger_batch`).
- **SC-002**: The Round 8 manifest lists exactly 287 ids, MG-1000..MG-1286, and the ledger's Round 8 block declares
  287 records.
- **SC-003**: The Round 4, 5 and 6 manifests are byte-identical to main before the change.
- **SC-004**: `mg_ledger validate` reports "ledger valid" on the repository; the ledger_cpp tests and the
  `^(governance|docs)\.` tests pass apart from failures already present on main.

## Assumptions

- Round 8 ends at MG-1286 (owner decision via the PM; AC-2 names MG-1000..MG-1286). MG-1287 up to the last id in the ledger are backlog
  ids; the count is read from the ledger and rises with every allocation (MG-3458, 2,172 ids, on 2026-12-12).
- The backlog block is a new top-level ledger key; tools that ignore unknown keys are unaffected.
- The batch commands of the ledger batch chore share this branch and follow the same rule.
- The ledger records MG-1287 onwards keep their content; only the round8 block, the new backlog block and the Round 8
  manifest change.
