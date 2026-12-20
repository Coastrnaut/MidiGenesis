# Feature Specification: A fresh, isolated workspace for every study cell

**Feature Branch**: `feat/g005-runner` (ledger id MG-1764)

**Created**: 2026-12-19

**Status**: Draft

**Input**: User description: "MG-1764 AC-1: Each cell gets a new workspace folder with its own cache. Before the cell
starts the runner logs the folder path and the hash of its file listing. Earlier cells' candidates are unreadable, and
receipts from another cell or arm are refused. Tests use dev fixtures; studies already recorded are not rerun. Test
backlog.cap_0290.ac01_apply_fresh_isolated_workspace_study."

## Background

A kit run (`mg_evidence kit run`, MG-1043) carries out a planned study: each planned attempt is one study cell (one
brief, one seed, one arm). Today every cell gets a work folder under the run folder, but nothing records what the folder
held when the cell started, there is no per-cell cache, and a stale folder left by an interrupted cell is reused as it
is. When a recorded run is replayed offline (`mg_evidence kit replay`, MG-1044), a recorded response (the cell's
receipt) is accepted when its file and checksum match the run's journal, even if the receipt itself was recorded for a
different cell, so one cell's answer can stand in for another's.

## Clarifications

### Session 2026-12-19

Autonomous defaults (reversible lead-style decisions; nobody was asked).

- Q: What is a "cell" here? → A: One planned attempt of a kit run (one brief, one seed, one arm); its id is the attempt
  id.
- Q: Where is the path and listing hash "logged"? → A: In the run's journal (`attempts.jsonl`), on the cell's `started`
  line, which is written before the cell's operation begins.
- Q: What does "earlier cells' candidates are unreadable" mean for an in-process operation? → A: Nothing an earlier cell
  produced is present in, or reachable through, the later cell's workspace or cache: each cell starts in a new empty
  folder with a new empty cache, the folder of every finished cell is removed before the next cell starts, and the cell
  is told only its own workspace and cache paths. The runner cannot police every file read an operation could attempt;
  the shipped operations read only their inputs and their own workspace.
- Q: What is a "receipt"? → A: A recorded response file (`responses/<attempt id>-<seq>.json`) that a replay feeds back
  to a cell instead of a model call.
- Q: What happens to a stale cell folder (left by a kill) on resume? → A: It is removed before the cell runs again; the
  rerun starts from an empty folder and its listing hash is the empty-folder hash.
- Q: Is any recorded study rerun to prove this? → A: No. Tests use planted dev plans in a scratch folder only.
- Q: Does `kit replay` also give each replayed cell a fresh workspace with its own cache? → A: Yes, the same fresh
  folder and cache; replay keeps no journal, so it logs nothing about it.
- Q: When a receipt is refused in replay, does the replay still exit 0? → A: Yes, exit 0 with the refusal listed on the
  cell's row and counted in `refused_receipts`, like `unavailable` items (replay is a report).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every cell starts clean and says so (Priority: P1)

An operator runs a planned study with several cells. Each cell gets its own new workspace folder with a cache folder
inside it. Before the cell's work begins, the run journal shows the folder and the hash of what the folder held (an
empty folder plus its empty cache), so a reader can check later that no cell started with another cell's leftovers.

**Why this priority**: it is the isolation the study's comparisons rely on.

**Independent Test**: CTest `backlog.cap_0290.ac01_apply_fresh_isolated_workspace_study` (part 1).

**Acceptance Scenarios**:

1. **Given** a planted plan of three cells whose test operation writes a candidate into its workspace and a note into its
   cache, **When** the operator runs it, **Then** each cell's `started` line names its own folder `work/<cell id>` and
   cache `work/<cell id>/cache`, and its listing hash equals the hash of an empty workspace with an empty cache.
2. **Given** the same run, **When** each cell's operation lists everything it can see in its workspace and cache, **Then**
   no cell sees a file written by an earlier cell.
3. **Given** a run interrupted after a cell started, leaving files in its folder, **When** the operator resumes, **Then**
   the rerun of that cell starts in an emptied folder and logs the empty-folder hash.

---

### User Story 2 - A replay refuses another cell's receipt (Priority: P1)

An operator replays a recorded run offline. If the journal of a cell points at a receipt that was recorded for a
different cell (or for a cell of a different arm), the replay refuses that receipt for the cell and reports it, rather
than feeding it to the cell.

**Why this priority**: a borrowed receipt silently turns one arm's answer into another arm's result.

**Independent Test**: CTest `backlog.cap_0290.ac01_apply_fresh_isolated_workspace_study` (part 2).

**Acceptance Scenarios**:

1. **Given** a recorded mock run of two transport-using cells, **When** it is replayed unchanged, **Then** every cell is
   `equal` and no receipt is refused.
2. **Given** the same run whose journal for cell B was edited to cite cell A's receipt file (with that file's correct
   checksum), **When** it is replayed, **Then** cell B is reported `refused: receipt of another cell` naming the receipt,
   and B's operation does not run.
3. **Given** a receipt whose recorded cell is not in the plan at all, **When** it is replayed, **Then** that cell is
   refused the same way.

### Edge Cases

- A cell whose folder cannot be created or emptied: the cell is recorded failed with
  `evidence.kit.cell_workspace` and the run continues with the next cell.
- Dry-run cells enter no operation and get no workspace (unchanged).
- A receipt with an unreadable or mismatching checksum stays `unavailable` (unchanged MG-1044 behaviour).
- A receipt that names the right cell but a different sequence number than the journal cites is refused as another
  cell's receipt would be (`refused: receipt sequence`).
- Runs recorded before this feature have no workspace fields on their `started` lines; readers treat them as absent.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: For every cell that enters its operation, `kit run` MUST create a new folder `work/<cell id>/` and inside it
  a new empty cache folder `cache/`, and give the operation both paths and no other run path.
- **FR-002**: If `work/<cell id>/` already exists when the cell is about to start (a kill left it), the runner MUST remove
  it first; if it cannot, the cell is recorded `failed` with code `evidence.kit.cell_workspace` and its operation does
  not run.
- **FR-003**: Before the operation starts, the cell's `started` journal line MUST carry `workspace` (relative path),
  `cache` (relative path) and `workspace_listing_sha256`: the sha256 of the folder's listing, one line per entry
  `<relative path>\t<dir|bytes>\t<sha256 or ->` (paths relative to the cell folder, `/` separators) in byte order,
  LF-terminated; `workspace` and `cache` are relative to the run folder with `/` separators.
- **FR-004**: After the cell ends, its whole folder (workspace and cache) MUST be removed before the next cell starts, so no
  later cell can find an earlier cell's candidate through its workspace or cache.
- **FR-005**: `kit replay` MUST check every receipt it feeds to a cell: the receipt's recorded attempt id MUST equal the
  cell's id and its recorded sequence MUST equal the sequence the journal cites; otherwise the cell is reported
  `refused: receipt of another cell <file>` (or `refused: receipt sequence <file>`), its operation does not run, and the
  replay counts it under `refused_receipts`; the replay still exits 0. Each replayed cell runs in a fresh
  `work/<cell id>/` with its own `cache/`, removed afterwards.
- **FR-006**: A receipt whose recorded attempt id names a cell of a different arm, or no cell in the plan, MUST be refused
  by FR-005 (the attempt id determines the arm).
- **FR-007**: No network, provider or model contact; real sends stay 0. Recorded studies are never rerun by the tests.

### Key Entities

- **Study cell**: one planned attempt (brief, seed, arm), id = attempt id.
- **Cell workspace**: `work/<cell id>/` with `cache/`, created empty, removed after the cell.
- **Listing hash**: sha256 of the sorted listing of the cell workspace at start.
- **Receipt**: a recorded response file `responses/<attempt id>-<seq>.json` (`mg.kit.response/1`).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted three-cell run, 3 of 3 `started` lines carry their own folder, cache and the empty-folder
  hash, and 0 cells see an earlier cell's file.
- **SC-002**: In the planted replay, 1 of 1 borrowed receipts and 1 of 1 unknown-cell receipts are refused, and the
  unchanged replay refuses 0.
- **SC-003**: A resumed cell whose folder held leftovers logs the empty-folder hash (1 of 1).

## Assumptions

- The kit run is the experiment runner's cell driver; other drivers are outside this feature.
- The listing hash is computed by the runner; operations do not compute it.
- The cache is per cell and discarded with the folder; nothing is shared between cells by design.
