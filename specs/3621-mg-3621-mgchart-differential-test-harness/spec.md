# Feature Specification: MG-3621 · F14 Differential test harness

**Feature Branch**: `speckit/f-catalogue-b` (implemented on the F-programme branch, gated in batch gate 20261217T051341Z at
source 4e3baefae)
**Created**: 2026-12-17
**Status**: Implemented (spec written after the gate, describing the feature as built and as accepted in the ledger)
**Input**: Ledger MG-3621 "F14 Differential test harness": a deterministic differential harness over malformed input,
interrupted writes, old clients and repeated exports, with minimized failures saved with seed and pin. Acceptance:
includes corrupt 006 memory, missing 058 native context, changed 147 manifest, a partial queue with a successful
sibling and two writers on one title. Programme row F14 (takeover plan, owner decision 115): run the native, CLI and
stdio contracts; no corruption on truncation, access failure or cancellation; reproduce each failure independently;
record whether each old failure still reproduces; repair or reject bad memory, reprove the 058 ceiling and quarantine
manifest drift; a failed or incomplete title never advances its pointer, even if the process returns zero.
Predecessors: MG-3618 (F11 consolidate core and Python), MG-3620 (F13 lossless readback).

## Clarifications

### Session 2026-12-17

Resolved autonomously with documented defaults (CLAUDE.md autonomy rule; reversible lead decisions).

- Q: No failure record is committed yet, so the replay of old failures never runs; must the replay path be exercised
  anyway? → A: Yes. Every run saves a record of the agreeing original funk case into its temporary folder, replays
  it, and requires an intact input hash and "does not reproduce", so the replay path is tested without a committed
  failure.
- Q: Does "pin" mean only the git revision? → A: No: the git revision (or none outside a checkout) plus the SHA-256 of
  the four tools and of the harness file, so a record names the exact binaries that produced it.
- Q: Do 006, 058 and 147 require the private titles? → A: No. They name failure shapes from the takeover plan; the
  harness reproduces each shape on synthetic stores and committed fixtures only.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The three chart-check contracts agree on malformed input (Priority: P1)

An engineer changes the chart reader or the check. The harness feeds the same seeded, non-musical mutations of the two
archival chart fixtures (a funk and an industrial chart) to the native check, the command-line check and the MCP
chart check over stdio (a modern client and a legacy client), and requires one identical answer from every leg.

**Why this priority**: three entry points that disagree on a damaged chart let a bad chart pass through one of them.

**Independent Test**: run the harness with seed 3621; it reports the case count, how many went through stdio and
0 new mismatches.

**Acceptance Scenarios**:

1. **Given** seed 3621 and 24 mutations per fixture plus each original, **When** the harness runs, **Then** every case
   gives the same canonical result on the native, CLI, modern stdio and legacy stdio legs (stdio only for valid UTF-8
   inputs up to 256 KiB).
2. **Given** a case where the legs disagree, **When** it is found, **Then** the harness shrinks it (lines, then bytes)
   while the legs still disagree and saves a record with the kind, case id, dialect, seed, pin (git revision, tool and
   harness hashes), per-leg result hashes and the minimized input, and the run fails.
3. **Given** committed failure records, **When** the harness starts, **Then** it replays each one, checks the stored
   input hash, and reports whether it still reproduces; one record can also be replayed alone.

---

### User Story 2 - Exports never corrupt the previous output (Priority: P1)

**Independent Test**: the export leg reports exported and refused counts and every check passes.

**Acceptance Scenarios**:

1. **Given** a chart that exports, **When** it is exported twice, **Then** both files are identical standard MIDI files.
2. **Given** a chart that is refused, a read-only target, a folder target or a missing parent folder, **When** export
   runs, **Then** it fails and the previous output (a sentinel file) is unchanged, and no temporary file is left behind.
3. **Given** an export that is killed at six different moments, **When** the target is read, **Then** it holds either
   the previous bytes or the complete new export, never a partial file.

---

### User Story 3 - The private queue store never advances a failed title (Priority: P1)

**Independent Test**: the store leg reports the injected faults and cancellations it hit and every check passes.

**Acceptance Scenarios**:

1. **Given** an injected failure at each of the first seven calls of the atomic write, the file replace (access
   failure) and the file copy, **When** a publish fails, **Then** the title's pointer is unchanged; when the fault is
   not hit, the switch completes.
2. **Given** a cancellation at each of the first three pre-switch checks, **When** it fires, **Then** the pointer is
   unchanged.
3. **Given** a truncated pointer file, **When** the title is recovered, **Then** it is refused, never read as empty.
4. **Given** two writers from different workspaces targeting one title (the 147 case), **When** the second uses a stale
   parent or the parent moves between its check and its switch, **Then** it is refused and the first writer's
   generation stays current.
5. **Given** a partial queue (the 058 case: one title fails mid-switch while its sibling succeeds) and a caller that
   swallows the error and exits zero, **Then** the sibling advances and the failed title keeps its pointer.

---

### User Story 4 - Damaged evidence is repaired, refused or quarantined (Priority: P2)

**Independent Test**: the memory, manifest, ceiling and old-client checks all pass.

**Acceptance Scenarios**:

1. **Given** a stored measurement (the 006 memory) replaced by a forged digest, a truncated entry, an empty file or
   bytes that are not JSON under the same valid-looking name, **When** it is read, **Then** it is never trusted, the
   value is recomputed, the entry is repaired in place, the repaired entry is reused, and no repair debris remains.
2. **Given** a proof whose manifest changed after it was recorded (the 147 manifest), **When** it is reproved, **Then**
   it is refused with "manifest drift", recorded once in the quarantine list, and the evidence file is kept.
3. **Given** missing native tools beside the scheduler (the 058 native context), **When** the conditional ceiling is
   requested, **Then** it is refused, never silently pruned; a verified native reply reproves the ceiling; an
   unverified reference is refused; an onset edit cannot use the ceiling.
4. **Given** an old plan schema, an MCP client with an unsupported protocol revision or a request without a revision,
   **When** they arrive, **Then** each is refused with a precise reason and the server keeps answering a later valid
   request.

### Edge Cases

- Inputs that are not valid UTF-8 or exceed 256 KiB skip the stdio legs (MCP carries text) but still run native and CLI.
- A known failure (same input hash as a committed record) is not reported as new.
- The harness is offline: no provider, REAPER, network or private data; all stores live in a temporary folder.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The harness is deterministic for a given seed and count: the same mutations in the same order, the same
  fault positions and the same verdicts. Only the moment at which an export is killed depends on timing; the
  requirement there (previous bytes or the complete export) must hold at any moment.
- **FR-002**: Mutations are non-musical byte and line operations: truncation, line truncation, bit flips, line delete,
  duplicate and swap, CRLF, NUL, token insertion, missing final newline, empty file, long line and bad UTF-8.
- **FR-003**: Each case runs through the native check, the command-line check, and the MCP check over stdio as a modern
  client and as a legacy client; results are compared in canonical form, and any error form counts as disagreement.
- **FR-004**: A disagreement is minimized and saved as a failure record (schema mg.differential.failure/1) with seed,
  pin and the minimized input; the run then fails.
- **FR-005**: Committed failure records are replayed at start and reported as still reproducing or not; a single
  record can be replayed alone. Every run also round-trips one record of an agreeing case (save, replay, intact hash,
  "does not reproduce").
- **FR-006**: Exports are repeatable byte for byte; refusals, access failures and cancellations never leave a partial
  or changed previous output.
- **FR-007**: The queue store keeps a title's pointer on every injected write fault, access failure and cancellation,
  refuses truncated pointers, refuses stale or moved-parent writers, and never advances a failed title in a partial
  queue even when the caller exits zero.
- **FR-008**: Damaged stored measurements are never trusted and are repaired in place by writing a new file beside the
  entry and replacing it in one step, so no reader sees a half-written entry; manifest drift is refused and
  quarantined once with the evidence kept; missing native context and unverified references refuse the ceiling.
- **FR-009**: Old plan schemas and unsupported or missing protocol revisions are refused with a precise reason.
- **FR-010**: The harness passes only when every check holds and there is no new mismatch.
- **FR-011**: Failure records and every store the harness writes contain only bytes derived from the committed
  fixtures and synthetic values; records are written under the test's build output, never into the repository, unless
  an engineer commits one deliberately as a known failure.

### Key Entities

- **Case**: id (fixture, index, mutation kind), dialect, bytes.
- **Failure record**: schema, kind, case, dialect, seed, pin (git revision, tool hashes, harness hash), per-leg hashes,
  input hash, input bytes.
- **Quarantine entry**: proof, manifest digest, reason.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: core.differential_harness passes with "differential_test: OK": 50 cases (2 originals + 48 mutations),
  0 new mismatches.
- **SC-002**: All 21 store fault positions and 3 cancellation positions keep the pointer when hit.
- **SC-003**: All 4 damaged memory forms are repaired; the changed manifest is quarantined exactly once.
- **SC-004**: Every committed failure record is reported as reproducing or not.
- **SC-005**: The harness finishes within its 15-minute limit on the Windows machine of record.

## Assumptions

- The archival fixtures are tests/fixtures/chart/funk-002.mgchart and industrial-035.mgchart (committed, non-private).
- 006, 058 and 147 name the archival cases of the takeover plan; the harness reproduces their failure shapes on
  synthetic stores, not on private titles.
- The harness runs on Windows where the experiment Python is configured; other platforms build the native leg only.
