# Feature Specification: Remove rounds 5: one labelled history area (RP-237)

**Feature Directory**: `specs/rp-237-remove-rounds-5-one`
**Created**: 2026-12-10
**Status**: Draft (move table and README draft only; no file is moved by this feature's agent)
**Input**: Research allocation row RP-237: "Move frozen research records whose hashes and registration paths allow it
under one labelled history folder with a README stating what each is and why it is kept; records that cannot move stay
and are listed."

## Owner basis (verbatim)

- O-18:14 (2026-12-10 18:14 EST, PM relay): "its needs to remove all mentions of rounds and things from tests and
  source code and documentation. we dont work in rounds anymore, its just current engineering work and the feature
  backlog, that is a big part of the refactor and simplification"
- O-18:15 (2026-12-10 18:15 EST): "All live files; frozen kept (Rec.)"
- For this row O-18:14 and O-18:15 supersede steer §4's "no folder renames".

## Terms

- **Record**: a tracked file under `docs/lab` (outside `docs/lab/engineering/`) that RP-189 classes as dated-record,
  frozen, registered or parked.
- **History folder**: one new folder, `docs/lab/history/`, keeping each record's path below `docs/lab/` (so
  `docs/lab/X/Y.md` becomes `docs/lab/history/X/Y.md`), with one README.
- **Unmovable record**: a record that is a registration path (RP-189's repath rule), hash-pinned or named by a
  manifest or frozen file, read by code, cited by a spec folder (gated specs are never edited), cited by a ledger record,
  or a parked documentation-system record.
- **Reader**: another tracked text file that contains the record's full path. Listing files (the audit inventories in
  TSV form and the cleanup inventories) are not readers.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is a reversible research-agent default, to be confirmed by the research lead.

- Q: Which name for the history folder? → A: `docs/lab/history/`, with each record's path below `docs/lab/` kept, so no
  two records collide and a reader can be re-pointed by adding one folder name.
- Q: Does a record cited by a ledger count as unmovable even though a ledger note could be updated? → A: Yes. Ledger
  records are evidence of a past state; their paths stay, as O-18:15 keeps frozen items.
- Q: What about records whose only readers are engineering docs? → A: Listed as "blocked: engineering doc readers";
  they move only with a paired engineering change (B26/B27), never by research alone.
- Q: What about relative links that use only a file name? → A: The table counts full-path readers; relative links are
  found when the move is made (FR-006 recount) and re-pointed in the same change.

## User Scenarios & Testing

### User Story 1 - Move table (Priority: P1)

The research lead gets one table listing every record with its verdict (can move, blocked, stays), reasons and proposed
new path, so the move can be made in one change later.

**Independent Test**: each row's verdict follows from its reader counts and reasons by the rule in Terms.

**Acceptance Scenarios**:

1. **Given** a registration, hash-pinned, manifest-named, code-read, spec-cited, ledger-cited or parked record, **When**
   the table is read, **Then** its verdict is "stays" with the reason.
2. **Given** a record with none of those, **When** read, **Then** it has a proposed path under `docs/lab/history/` and
   its doc and engineering-doc reader counts.

### User Story 2 - History README draft (Priority: P2)

A draft README for the history folder says in plain English what the folder holds, why records are kept, how to find a
record by its old path, and lists the records that stay elsewhere with reasons.

**Independent Test**: the draft names every unmovable record (by group with a count, and the full list in the table)
and explains each reason in words.

### User Story 3 - Move procedure (Priority: P3)

A short written procedure for the later move: byte-identity check (sha256 before and after), reader re-pointing, the
allow-list update and the checks to run.

**Independent Test**: each acceptance item of the allocation row maps to a step.

### Edge Cases

- A record listed in RP-233's allow-list as a folder kept for its dated content (for example the audit folder): its
  files still get their own verdict.
- A record added after RP-189's walk commit: not in the table; the move change recounts first.
- A record that is both read by another record and moving with it: both move; the reader is re-pointed in the same
  change.
- This feature's own output folder sits inside the audit folder: it is listed by the move change's recount, not here.

## Requirements

### Functional Requirements

- **FR-001**: The feature MUST write a move table with, per record: path, RP-189 class, reader counts by area (docs,
  engineering docs, code, specs, ledgers, manifests), verdict, reasons and proposed path.
- **FR-002**: 0 registration paths, frozen.json-named paths or hash-pinned paths get a proposed path.
- **FR-003**: The feature MUST write a README draft for the history folder in plain English.
- **FR-004**: The feature MUST write the move procedure, including a sha256 before-and-after check for every moved file.
- **FR-005**: The feature MUST NOT move, rename, edit or delete any file; the moves, the re-pointing and the allow-list
  update stay open with blockers named: this run's no-move rule, RP-234 (renames by purpose, same reader check), and
  engineering's B26 and B27 (no MG id yet) for readers and the allow-list check.
- **FR-006**: The procedure MUST require a fresh recount of records and readers at the move commit.
- **FR-007**: The procedure MUST require RP-233's allow-list to be updated in the same change (moved paths replaced
  by their new paths, kept paths unchanged), and every reader re-pointed, with 0 dangling readers after.

### Key Entities

- **Move row**: as FR-001.
- **README draft**: purpose, how to find a record, groups kept elsewhere with reasons.

## Success Criteria

- **SC-001**: 100% of RP-189 records still tracked at the drafting commit have a row.
- **SC-002**: 0 unmovable records with a proposed path.
- **SC-003**: Every unmovable group in the README has a count matching the table.

## Assumptions

- RP-189's inventory (walk commit `23c675bff`) is the record list; files added since are outside this table.
- RP-233's allow-list and RP-189's registration list are read only.
- No build, token, ctest or money is used; no holdout path is walked; the run-rulings file and run outputs are not read.
