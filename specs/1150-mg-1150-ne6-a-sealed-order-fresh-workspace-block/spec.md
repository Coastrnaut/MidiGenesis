# Feature Specification: NE6' a, sealed order, fresh workspace, block reservation

**Feature Branch**: `round8/specs` (spec folder `specs/1150-mg-1150-ne6-a-sealed-order-fresh-workspace-block`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1150 (allocated in 155f0642d from the engineering allocation draft, steer.md 844e3741f §6 "NE6'", slices
N1 and N2; research table row B4; priority P1; batch S2). Scope as drafted: "N1 sealed order file and fresh isolated
workspace per cell; N2 pair and block reservation only through the MG-1079 journal API (no second journal)."
Acceptance as drafted: `ne6.reserve_last_2u`: two concurrent drivers (zero sends) cannot both reserve the last 2U;
sealed-order tamper refused; prior-cell planted candidate unreadable. Predecessors: MG-1079 (FR-002, one durable
journal), MG-1127 (FS-A safe spend path and mock adapter), MG-1134 (FS-C records), MG-1027 (`runBounded` in
mg_platform). Steer §9: until B2 closes, NE6' stays blocked for any send; this feature is zero-send only. Research
inputs (research/paper, input files, not ledger edges): design v6.9
(`docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v6.9.md`) §11-§13 (sealed order, blocks of 10 pairs,
block containment 20U / 16U, journal lock on process death), b103 part 1 §2.2 (one containment level, the block) and
part 2 row "Workspace isolation (b101 M8)"; F0 receipt row 7 in `docs/lab/research-review-audit/rp-200/f0-receipt-review.md`;
RP-202 fixture review rows 1-3 and 7 (`docs/lab/research-review-audit/rp-202/fixture-review.md`).

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: The drafted test says "the last 2U", but the design reserves only at the block (pairs reserve nothing); what
  does the driver reserve? → A: The whole block amount is authoritative (research answer, lead relay, design v6.9 §13,
  research/paper b8eba8be9): "Core and extension blocks reserve 20U (10 pairs), the pilot block 16U, a dev round
  2sU_dev (= 16U_dev at s = 8), the verification block V"; "Pairs and cells reserve nothing: dispatch moves kappa x w_ue
  from R_block to H"; "A block starts iff Cap_p - [kappa(S_p + H_p) + R_p] >= mU, the global sum + mU stays within the
  operating cap and the §11 headroom holds." No 2U variant exists. `ne6.reserve_last_2u` keeps its name and checks that
  each block-start test uses that block's m (20, 16, 16_dev or V); the driver never reserves per pair or per cell.
- Q: Where does the driver get the sealed sha256 to compare against? → A: Only from the run's protocol or freeze record,
  given by an explicit option; a hash file lying beside the order file is never trusted.
- Q: How is "the prior cell's candidate is unreadable" shown? → A: The previous cell's workspace is closed (made
  read-only and moved under the run's record folder) before the next cell starts, the next cell starts in its own empty
  workspace as its working folder, and every file a cell reads is listed with its sha256 in the cell log; the test
  checks that the planted candidate's sha256 is absent from that list.
- Lead decision 2026-12-10 (reversible): there is one quiet-window convention (shared with MG-1145 and MG-1152): a
  quiet window is active while the machine-wide marker file `.claude/worktrees/build-tokens/quiet-window` exists in the
  main checkout; protected roots are the absolute paths listed one per line in that file or in the sibling
  `.claude/worktrees/build-tokens/protected-roots.txt`. The driver reads these by default; `--quiet-flag FILE` and
  `--protected-roots FILE` become optional test overrides (as are the environment variables `MG_QUIET_WINDOW` and
  `MG_PROTECTED_ROOTS`).
- Lead decision 2026-12-10 (reversible): exit codes follow the MG-1023 table: 0 done, 7 every refusal (the `ne6.*`
  code tells them apart), 2 usage, 3 io, 1 only for an internal error. This replaces the earlier exit 1 for refusals.

## User Scenarios & Testing *(mandatory)*

The users are the engineering lead, who runs the study's pair driver (NE6') later on a paid key, and the ST/RT money
reviewers, who must see before any send that the driver follows one sealed order, isolates every cell and cannot
reserve money outside the MG-1079 journal.

### User Story 1 - The driver follows one sealed order file and refuses a tampered one (Priority: P1)

The driver reads the study's sealed order file (the random order of briefs, with arm orientation per pair, sealed by a
sha256 recorded before the run). It runs pairs strictly in that order, in blocks of 10 pairs, and refuses to start if the
file's sha256 differs from the sealed value or if any line was reordered, added or removed.

**Why this priority**: N1; design v6.9 §11 and m15 (one random sealed order, core = the first n_G briefs, blocks of 10);
a tampered order could pick favourable briefs.

**Independent Test**: on a synthetic sealed order, the driver's dry run lists pairs in file order; a planted one-byte
change, a swapped line and a removed line are each refused before any cell starts.

**Acceptance Scenarios**:

1. **Given** a sealed order file and its recorded sha256, **When** the driver starts, **Then** it checks the hash and
   runs pairs in file order, block by block.
2. **Given** an order file with one changed byte, swapped lines or a removed line, **Then** the driver refuses with
   "sealed order changed" and starts nothing.
3. **Given** a restart after a stop, **Then** the driver resumes at the next unstarted pair of the same order, never
   reorders or skips.

---

### User Story 2 - Every cell runs in a fresh, isolated workspace (Priority: P1)

Each cell (one brief in one arm) gets its own new, empty workspace folder whose empty listing is hashed and logged
before start. Engine caches are per cell or cleared. Nothing a previous cell wrote can be read by the next.

**Why this priority**: N1; b101 M8 workspace isolation; a prior cell's candidate leaking into the next cell would bias
the comparison.

**Independent Test**: a planted case where the previous cell's candidate file exists in a known location: the next
cell cannot read it in the FR-004 sense (its old path no longer exists, the next cell works only in its own new
workspace, and the candidate's sha256 is absent from the next cell's read list), and the per-cell log records the
workspace path and the empty-listing hash.

**Acceptance Scenarios**:

1. **Given** a new cell, **When** it starts, **Then** its workspace is new and empty, and the log records its path and
   the empty-listing hash.
2. **Given** a planted candidate from the prior cell, **Then** opening its old path from the new cell fails, and its sha256
   appears in none of the new cell's read-list entries (FR-004).
3. **Given** a workspace that is not empty at start, **Then** the driver refuses the cell before any request.

---

### User Story 3 - Reservations go only through the MG-1079 journal, at the block (Priority: P1)

The driver reserves money only through the MG-1079 journal API: a block start reserves the block's amount mU (20U for
core and extension blocks, 16U for the pilot block, 16U_dev for a dev round at s = 8, V for the verification block), and
a block starts only when Cap_p - [kappa(S_p + H_p) + R_p] >= mU, the global sum plus mU stays within the operating cap
and the §11 headroom holds. Pairs and cells reserve nothing; dispatch and settlement move amounts inside that block as the
journal defines. There is no second journal, no private counter and no reservation path outside the API. Two drivers
racing for the last reservable amount cannot both get it.

**Why this priority**: N2; steer §6 NE6' and §9; F0 row 7 and RP-202 row 1 (competing processes).

**Independent Test**: `ne6.reserve_last_2u`: for each block kind (core/extension m = 20, pilot 16, dev 16_dev,
verification V) the block-start test uses that block's m: headroom of exactly mU starts the block and headroom one
micro-USD short is refused; and two driver processes (mock adapter, transport spy 0 sends) racing on a journal whose
headroom is exactly one block's mU get exactly one start, the other refused; the journal invariant holds after each.

**Acceptance Scenarios**:

1. **Given** a journal with headroom for exactly one block's mU and two concurrent drivers, **When** both try to
   reserve, **Then** exactly one succeeds, the other is refused with the journal's refusal code, and 0 sends happen.
2. **Given** a driver build, **Then** a source and link check shows no money bookkeeping outside the MG-1079 API (no
   second journal file, no private reserve counter).
3. **Given** a block start one micro-USD short of the block amount, **Then** the block is refused before any cell
   starts.
4. **Given** each block kind (core, extension, pilot, dev round, verification), **Then** its block-start check uses
   that kind's m (20, 20, 16, 16_dev, V) and no other amount.

### Edge Cases

- A quiet window is active: driver runs and tests do not start; the frozen bin-root, freeze worktree, reserve-build
  binaries and MidiGenesis-out run folders are never read or written.
- B2 still open (steer §9): the driver refuses any real send; only the mock adapter is allowed.
- The order file is shorter than the core count: the driver runs what is there and reports the short count; it never
  invents briefs.
- Workspace creation fails (disk full, permission): the cell is refused before any request; no reservation moves.
- A block start is refused by the journal: the run stops with that code; no later block starts.
- A resume names a different order file than the run started with: refused as "sealed order changed".
- A block amount overflows int64 micro-USD: refused before any journal call.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The driver MUST read one sealed order file and refuse to start when its sha256 differs from the sealed
  value given by the run's protocol or freeze record (never from a hash file beside the order file), naming "sealed
  order changed".
- **FR-002**: The driver MUST run pairs in file order in blocks (10 pairs for core and extension blocks, 8 for the pilot block, s = 8 for a dev round,
  no pairs for the verification block, design v6.9 §12-§13), resume after a
  stop at the next unstarted pair, and never reorder, skip or add pairs.
- **FR-003**: Every cell MUST run in a new, empty workspace whose path and empty-listing hash are logged before start;
  a non-empty or uncreatable workspace MUST refuse the cell before any request.
- **FR-004**: A cell MUST NOT be able to read any file written by another cell: the previous cell's workspace MUST be
  closed (read-only, moved under the run's record folder) before the next cell starts, every file a cell reads MUST be
  listed with its sha256 in the cell log, and engine caches MUST be per cell or cleared before the cell starts.
  "Cannot read" means: the prior cell's files no longer exist at any path the next cell is given, the next cell's only
  working folder is its own new workspace, and no prior-cell file's sha256 appears in the next cell's read list. This is
  path confinement plus closing, not an operating-system sandbox; the limit is stated in the cell-isolation evidence
  and no stronger claim is made.
- **FR-005**: All money reservation, dispatch and settlement MUST go through the MG-1079 journal API; the driver MUST
  keep no second journal or private counter.
- **FR-006**: The driver MUST reserve only at the block (never per pair or per cell); a block start MUST reserve that
  block kind's amount mU (core and extension 20U, pilot 16U, dev round 16U_dev at s = 8, verification V) through the
  journal, and MUST be refused, before any cell of the block starts, unless Cap_p - [kappa(S_p + H_p) + R_p] >= mU, the
  global sum plus mU stays within the operating cap and the §11 headroom holds. The rule is evaluated by the MG-1079
  journal under its lock, never by the driver alone. At block end the driver MUST release the block's unspent remainder
  through the journal (held requests stay encumbered). After a refused block start the driver MUST stop the run with the
  journal's refusal code and start no later block of any kind.
- **FR-007**: Concurrent drivers on one journal MUST NOT together reserve more than the headroom.
- **FR-008**: While B2 is open, the driver MUST refuse every real provider send; all tests MUST use the mock adapter
  and the transport spy (0 sends) and read no key file.
- **FR-009**: Driver runs and tests MUST NOT start during a quiet window and MUST NOT touch the frozen bin-root, the
  freeze worktree, the reserve-build binaries or the MidiGenesis-out run folders. A quiet window is active while the
  machine-wide marker file `.claude/worktrees/build-tokens/quiet-window` exists in the main checkout, and the protected
  locations are listed one absolute path per line in that file or in the sibling `protected-roots.txt` (no machine path
  is built in; `--quiet-flag` and `--protected-roots` are test overrides only); the driver refuses (exit 7) with `ne6.quiet_window` or `ne6.protected_path` before any journal or workspace work.
- **FR-010**: All money amounts MUST be integer micro-USD; an amount that overflows MUST be refused (`ne6.amount_overflow`)
  before any journal call.
- **FR-011**: Driver logs and records MUST hold only paths, hashes, ids, codes and amounts: no key, credential, secret or
  Q field.

### Key Entities

- **Sealed order file**: the ordered list of pairs (brief, orientation) and its sealed sha256.
- **Cell workspace**: the per-cell folder, its path and empty-listing hash.
- **Block reservation**: the journal entry that reserves a block's amount.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 planted order tampers (byte change, swap, removal) are refused before any cell starts.
- **SC-002**: In the planted case (run in each of the race test's repetitions), the prior cell's candidate sha256 appears
  in 0 later cells' read lists and its old path cannot be opened by the next cell; 100% of cell log lines carry a
  workspace path and empty-listing hash.
- **SC-003**: Every block kind's start check uses its own m (5 of 5 kinds); in the two-driver race on one block's mU,
  exactly 1 block start succeeds in every repetition (at least 20 repetitions), with
  0 sends.
- **SC-004**: The block-start-one-micro-short fixture is refused; the journal invariant holds after every fixture.
- **SC-005**: Existing MG-1079 and fullsong mock tests pass unchanged.

## Assumptions

- The journal API, its lock, refusal codes and invariant come from MG-1079 FR-002; this feature only calls it.
- The mock adapter and transport spy come from MG-1127; cell records from MG-1134; child process launching and bounds
  from MG-1027.
- Kill and restart handling, own-PID tracking and the operator log are MG-1151.
- The sealed order itself (brief pool, salt, seal) is produced by the study's custodian, not by this feature; the
  tests use a synthetic order.
