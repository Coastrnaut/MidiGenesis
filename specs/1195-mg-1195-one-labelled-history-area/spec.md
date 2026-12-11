# Feature Specification: One labelled history area

**Feature Branch**: `specs/r8-1187-1196` (spec folder `specs/1195-mg-1195-one-labelled-history-area`)

**Created**: 2026-12-11

**Status**: Draft

**Input**: MG-1195 (allocated from the engineering allocation draft, section F3 "remove rounds"; batch R1). Owner, PM
session 2026-12-10 18:14/18:15 EST: remove round wording from all live files, frozen kept; "All live files; frozen
kept". Scope as drafted: "Frozen engineering round records (docs/lab/engineering/rounds/, dated plans) move under one
history folder only where no hash pin or repath.cpp registration path exists; the rest stay with a pointer README;
readers updated. Research B26: also every engineering reader (62 files in tests, tools, scripts, cmake) of
docs/lab/round* paths renamed by RP-234/237, updated in the same gated change as RP-234; this is the non-parked home
for reader repoints RP-223 waves need." Acceptance as drafted: "registration-path list byte-identical; every moved
file's blob hash unchanged; 0 dangling readers (MG-1053); dangling-reader check (MG-1053 links + MG-1006 docs-read
trace) fails on a planted dangling docs/lab reader before RP-223's first wave." Predecessors: MG-1184 (inventory),
MG-1194 (living docs reworded).

Measured on `c034e1d7c` (read-only):

- `docs/lab/engineering/rounds/` holds 685 tracked files: `archive/` 7, `post-experiments-sweep.md` 1, `round2/` 3,
  `round3/` 334, `round4/` 22, `round5/` 10, `round6/` 204, `round7/` 54, `round8/` 50.
- One registration path lives there: `rounds/round6/claim-table-rules.md` (also pinned by
  `scripts/experiments/frozen.json`).
- 647 of the 685 files are named in gated spec folders or ledger records, which are never edited.
- About 389 tracked files outside `rounds/` name a `rounds/` path (tests, tools, scripts, cmake, src). Code reads
  `rounds/archive/autocreator-round1..5.md`, `rounds/round6/id-map.json` and `rounds/round8/round8-plan.md`
  (`tools/ledger`), and the dated plan list of `bind` (named in one list by MG-1191).
- 64 tracked files in tests, tools, scripts and cmake name research paths `docs/lab/round*` that RP-234 and RP-237
  rename.
- Research mirror: RP-237 moves research records to `docs/lab/history/` keeping each path below `docs/lab/`, with one
  README and an unmovable list; RP-234 renames 48 research paths; RP-223 runs merge waves.

## Clarifications

### Session 2026-12-11

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Where is the history folder and how are paths kept? → A: `docs/lab/engineering/history/`, keeping each path
  below `docs/lab/engineering/rounds/` (so `rounds/round6/x.md` becomes `history/round6/x.md`), mirroring RP-237's
  `docs/lab/history/`.
- Q: Does `docs/lab/engineering/autocreator.md` (a dated plan) move? → A: No. CLAUDE.md names it and the ledger reads
  it as the default plan; it stays and the history README points to it. Moving it needs a CLAUDE.md change by the
  owner.
- Q: Does `rounds/round8/` move although parts are recent? → A: Yes, like the others, unless a file is pinned; its
  code readers (`round8-plan.md` in `tools/ledger`) are repointed in the same change.
- Q: Must the engineering moves wait for research's RP-234? → A: No. The engineering moves land on their own; only the
  64 readers of research paths wait, each landing in the same gated change as its research rename.
- Q: Which citations count as frozen and resolve through the path map? → A: Text in `specs/` folders, in `.autonomy/`
  and inside the history folder itself; all other readers are live and are repointed.

## User Scenarios & Testing *(mandatory)*

The users are readers of the engineering docs, the tools and tests that read old records, the reproducibility of
recorded evidence, and research's renames that need engineering's readers repointed.

### User Story 1 - One labelled history folder (Priority: P1)

A reader finds every movable engineering round record under one history folder with a README saying what each part is
and why it is kept; `docs/lab/engineering/rounds/` keeps only unmovable files and a pointer README.

**Why this priority**: it is the owner's "one labelled history area"; live folders then carry no round names.

**Independent Test**: every moved file has the same blob hash at its new path; the registration list is
byte-identical; the pointer README names every file left behind with its reason.

**Acceptance Scenarios**:

1. **Given** the move table, **When** the move lands, **Then** each moved file's blob hash at its new path equals its
   old blob hash, and `mg_ledger registration-unchanged --base <before>` passes.
2. **Given** a file left in `rounds/`, **When** a reader opens the pointer README, **Then** the file is listed with its
   reason (registration, hash pin with path).

---

### User Story 2 - Every live reader still resolves (Priority: P1)

Every tool, test, script, build file and living doc that named a moved path (engineering or research) names the new
path, and the dangling-reader check finds 0 dangling readers.

**Why this priority**: a missed reader breaks a build, a test or a record lookup.

**Independent Test**: the dangling-reader check passes on the change and fails on a planted dangling reader.

**Acceptance Scenarios**:

1. **Given** the change, **When** the dangling-reader check runs, **Then** it reports 0 dangling readers.
2. **Given** a planted reader that names a missing `docs/lab` path, **When** the check runs, **Then** it fails and
   names that reader.
3. **Given** the ledger and bind lookups, **When** `mg_ledger validate`, `evidence` and `owner-review` run, **Then**
   their outputs are identical to before.

---

### User Story 3 - Frozen citations still verifiable (Priority: P2)

A gated spec or ledger record that cites an old path still leads a reader to the file, through the path map, without
editing the frozen record.

**Why this priority**: frozen records must stay byte-identical and still be checkable.

**Independent Test**: every old path cited in `specs/` or `.autonomy/` resolves through the path map to a file with
the same blob hash.

**Acceptance Scenarios**:

1. **Given** an old path cited by a gated spec, **When** it is looked up in the path map, **Then** it maps to an
   existing file whose blob hash equals the blob at the old path in the base commit.

### Edge Cases

- `rounds/round6/claim-table-rules.md` (registration path, pinned by `frozen.json`): stays.
- A file whose path and hash are recorded together (a manifest, a frozen list): stays, listed in the pointer README.
- A file read by code: moves with its reader repointed in the same change, unless pinned.
- Readers inside gated spec folders and ledger records: never edited; they resolve through the path map.
- Research renames (RP-234, RP-237) not yet landed: the engineering repoint for them lands in the same gated change as
  the research rename; until then those 64 readers are listed, not edited.
- A moved record that cites another moved record: a frozen citation (inside the history folder), never edited,
  resolved through the path map.
- Holdout paths: never read, listed or moved.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: A move table MUST list every tracked file under `docs/lab/engineering/rounds/` with its decision
  (`move` or `stay`), its new path, and for `stay` its reason (`registration`, `hash-pinned`).
- **FR-002**: A file MUST stay when it is a registration path or is hash-pinned: its path and its sha256 or blob hash
  appear together (on one line or in one JSON object) in a committed file. A citation by path alone does not pin a
  file; it resolves through the path map. Every other file MUST move. (This is less strict than RP-237, where any
  spec or ledger citation pins a record; under that rule 647 of the 685 engineering files would stay.)
- **FR-003**: Moved files MUST go to `docs/lab/engineering/history/`, keeping their path below
  `docs/lab/engineering/rounds/`, with one README that says what each part is and why it is
  kept (one section per subfolder: `archive`, `round2`..`round8`, `post-experiments-sweep.md`, with dates and what
  each holds); each move MUST keep the file's bytes (blob hash unchanged) and be done with history-preserving moves.
- **FR-004**: Every move MUST be appended to `docs/lab/history-words/engineering-path-map.tsv` (`old_path new_path
  MG-1195`).
- **FR-005**: Every live reader (code, tests, scripts, build files, living docs) of a moved path MUST be repointed in
  the same change; gated spec folders and ledger records MUST NOT be edited.
- **FR-006**: `docs/lab/engineering/rounds/` MUST keep a pointer README listing every file that stays, with its
  reason, and pointing to the history folder.
- **FR-007**: The dangling-reader check (MG-1053 links plus MG-1006 docs-read trace) MUST report 0 dangling readers,
  MUST resolve citations in frozen records (text in `specs/`, `.autonomy/` and the history folder) through the path map, and MUST fail on a planted dangling `docs/lab`
  reader; the planted case MUST be the registered test `governance.history_dangling_reader_planted`, which passes
  only when the check fails and names the planted reader. The check and this test MUST land (on their own if the moves
  are not ready) before RP-223's first research wave.
- **FR-008**: The 64 engineering readers of research paths renamed by RP-234 and RP-237 MUST be repointed in the same
  gated change as each research rename (the research rename and the reader repoint are both in the revision one batch
  gate records), using research's rename table.
- **FR-009**: The registration list MUST stay byte-identical (`mg_ledger registration-unchanged` passes) and
  `mg_ledger validate`, `evidence` and `owner-review` outputs MUST stay identical.
- **FR-010**: No holdout path MUST be read, listed or moved.
- **FR-011**: The moves, the path-map rows and the live-reader repoints MUST land in one commit; if the dangling-reader
  check fails on it, the commit is not merged (nothing is left half moved).
- **FR-012**: Evidence MUST be written to the spec folder's `evidence/`: `move-table.tsv`, `readers.tsv`,
  `research-readers.tsv`, and before and after captures of `validate`, `evidence` and `owner-review`.

### Key Entities

- **Move row**: old path, decision, new path, reason, blob hash.
- **Reader row**: reader path, line, old path, new path, kind (`code`, `test`, `script`, `build`, `living-doc`,
  `frozen-citation`).
- **Path-map row**: old path, new path, feature.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of moved files keep their blob hash; 0 registration paths changed.
- **SC-002**: 0 dangling readers; the planted-reader test fails as expected (the test passes by seeing the failure).
- **SC-003**: 100% of old paths found by a text search of `specs/`, `.autonomy/` and the history folder resolve
  through the path map to a file with the same blob hash.
- **SC-004**: `validate`, `evidence` and `owner-review` outputs identical before and after.

## Assumptions

- `docs/lab/engineering/autocreator.md` stays in place (named by CLAUDE.md, read by the ledger as the default plan).
- MG-1184's inventory, MG-1186's path map, MG-1053's link check and MG-1006's docs-read trace exist; MG-1191 has
  named the dated plan files in one list.
- Research's rename tables for RP-234 and RP-237 are the source for FR-008; engineering never renames research files.
