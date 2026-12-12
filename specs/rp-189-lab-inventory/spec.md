# Feature Specification: docs/lab dispositions and the first main cleanup batch

**Feature Directory**: `specs/rp-189-lab-inventory`
**Created**: 2026-12-12
**Status**: Draft
**Input**: Research items RP-189, RP-223, RP-295, RP-484, RP-302, RP-290, RP-323 and RP-757 in
`docs/lab/paper/ledger.json` (research cleanup lane B, owner direction 2026-12-12: cleanup and technical debt first).
PM additions the same day: a `main_action` column with sizes and MB per area, aggressive dispositions toward a
documents folder of fewer than 40 files, and a first main batch prepared as a local branch.

Earlier work on RP-189 lives in `specs/rp-189-docs-lab-inventory-merge/` (2026-12-10 map of 1,422 files). This folder
covers the eight items together and replaces nothing in that folder; it reads it as an input.

## Terms

- **Research-owned file**: a path from `git ls-files docs/lab` on research/paper or on origin/main that is not under
  `docs/lab/engineering/` and whose path does not contain the holdout folder name (never listed, opened or hashed).
- **Reader**: another tracked file that names the file's path. A **code reader** is under `src/`, `tests/`, `tools/`,
  `cmake/`, `scripts/`, `.github/`, or is a CMake file. A **doc reader** is any other tracked text file; relative
  Markdown links are resolved and counted. A file whose own folder is named by code is "read through its folder"
  (RP-484) and is never treated as orphaned.
- **Disposition** (the end state after X06): `keep-main`, `keep-research-only`, `merge-into:<path>`,
  `archive-after-X06`, or `ask-owner`.
- **Main action** (what main does now): `delete-from-main` (the file stays on research/paper and in git history),
  `trim` (content moves into the merge target, then the file leaves main), `move`, `keep`, or `none (not on main)`.
- **Living document**: a maintained prose document a person reads to do current work. Frozen files, run records,
  evidence, data read by code and generated views are not living documents.
- **Protected file**: a frozen file, a registration path (`tools/ledger/repath.cpp` and the paths named in tracked
  `frozen.json` files), evidence of a run, a run or decision record, a parked documentation-system record, the
  research ledger, or the rules set.

## Clarifications

### Session 2026-12-12

Autonomous run: each question resolved with the recommended default (reversible research decision).

- Q: Which area does the first main batch take? → A: the top level of `docs/lab/research-review-audit/` (dated
  review working notes, the largest set of unread research files), without its subfolders.
- Q: Which remaining docs may the batch edit to fix references? → A: research-owned docs that are not protected and
  not read by code: other `research-review-audit/` notes, `docs/lab/research-review.md`, `docs/lab/README.md` and the
  paper's README, reviews, findings-backlog, candidate-studies, argument-map and technical-report. A file with any
  other reader stays out of the batch.
- Q: How is a reference to a deleted file fixed? → A: the plain path becomes `research/paper:<path>`; a Markdown link
  becomes its link text followed by `(research/paper:<path>)`. Mentions of a file name without its folder are left as
  they are.
- Q: Does "no deletion before X06" forbid deletion from main? → A: no; bytes stay on research/paper and in git history
  (PM direction 2026-12-12). This is listed as an owner check in the summary.
- Q: Are files only on research/paper counted toward the 40? → A: no; the count is of living documents on main.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One disposition per file (Priority: P1)

Codex and the lead plan repository cleanup batches. They read one table and know, for every research-owned docs/lab
file, whether it stays on main, stays only on research/paper, merges into a named living document, retires after
X06, or needs the owner. They never guess.

**Independent Test**: every research-owned path appears exactly once in `docs/lab/idea-inventory/lab-dispositions.tsv`
with a disposition, a one-line reason and a main action.

**Acceptance Scenarios**:

1. **Given** the two trees, **When** the table is built, **Then** its row count equals the union of research-owned
   paths and no path contains the holdout folder name.
2. **Given** a frozen or registration path, **When** it is classed, **Then** its disposition is `keep-main` and its
   main action is `keep`.
3. **Given** a file read by code (directly or through its folder), **When** it is classed, **Then** its main action
   is `keep`.

### User Story 2 - A short summary with the path below 40 (Priority: P1)

The owner and the PM read one page: counts by disposition, the merge groups, the MB saved on main per area, the list
of living documents after the merges, the retired one-off studies with their locations (RP-302), and the owner
questions.

**Independent Test**: `docs/lab/idea-inventory/lab-dispositions.md` states each count, which match the table.

**Acceptance Scenarios**:

1. **Given** the table, **When** the summary is read, **Then** the counts by disposition and main action match the
   table's rows, and the research living-document count after merges is below 40.

### User Story 3 - First main batch (Priority: P2)

The PM receives a local branch made from origin/main that deletes one named area's eligible files from main and
fixes every reference to them in the remaining docs, so the lead can gate it.

**Independent Test**: the branch differs from origin/main only by the batch deletions and the reference fixes; no
remaining tracked file names a deleted path without the `research/paper:` prefix.

**Acceptance Scenarios**:

1. **Given** the batch rules, **When** the branch is built, **Then** it holds fewer than about 200 deletions, none of
   them protected, read by code, the research ledger or the rules set.
2. **Given** a remaining doc naming a deleted file, **When** the batch is applied, **Then** that mention points to
   `research/paper:<path>` and no Markdown link to the deleted file remains.

### Edge Cases

- A file read only by a gated spec, by engineering-owned docs, by `.autonomy`, by CLAUDE.md or by a frozen file is
  not put in the batch, since research may not edit those readers. Engineering's own disposition list
  (`specs/1099-…/disposition-list.tsv`) is an inventory, not a reader that breaks.
- Locators in the ledger's `split.src` are read at a named commit, so they do not block a deletion. Pointers written
  as `research/paper:<path>` never block one.
- A one-line "Merged into …" pointer file is deleted from main, its content already being in the target.
- Files only on research/paper (raw findings, idea inventory) are `keep-research-only`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The table lists every research-owned file once, with columns path, on_main, size, last_commit,
  code_readers, doc_readers, readers, disposition, reason, main_action (RP-189, RP-484).
- **FR-002**: Protected files get `keep-main` (or `archive-after-X06` for run and decision records) and main action
  `keep`; none is in any merge list or batch (RP-189, RP-223).
- **FR-003**: Files read by code, directly or through their folder, keep main action `keep` (RP-484).
- **FR-004**: Raw findings and working files that exist only on research/paper are `keep-research-only` (owner 12-12).
- **FR-005**: Each living document stays `keep-main`; each other prose file that duplicates or feeds one is
  `merge-into:<target>` (RP-223, RP-295, RP-323); lab guides that duplicate a public guide merge into it (RP-295,
  RP-290).
- **FR-006**: Dated working notes, archived paper material and finished one-off studies are `archive-after-X06`
  with main action `delete-from-main`; the summary lists the retired studies with their locations (RP-302).
- **FR-007**: The summary gives counts by disposition and main action, MB per area on main, the merge groups, the
  living documents after merges (fewer than 40), and the owner questions (RP-295, RP-757).
- **FR-008**: The batch branch is made from origin/main, holds deletions from one named area only, fewer than about
  200 files, and the reference fixes; it is committed locally and never pushed by research.
- **FR-009**: Nothing on research/paper is moved, merged or deleted; the ledger, CLAUDE.md, frozen files,
  deviations.md, steer.md, Codex TSVs and docs/lab/owner are not edited, and the last three are not opened.
- **FR-010**: Each of the eight items gets a proposed status with a reason in `status.md`.

### Key Entities

- **Disposition row**: one research-owned path and the ten columns of FR-001.
- **Merge group**: one target living document and the files that merge into it.
- **Batch**: a named area, its deleted paths, their MB, and the reference fixes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of research-owned paths have exactly one row; 0 rows contain the holdout folder name.
- **SC-002**: 0 protected or code-read files have main action `delete-from-main` or `trim`.
- **SC-003**: The research living-document count after the merges is below 40.
- **SC-004**: The batch deletes fewer than about 200 files and leaves 0 plain mentions or Markdown links to a deleted
  path in the remaining tracked files.
- **SC-005**: All eight items have a proposed status.

## Assumptions

- Reader counts come from path mentions; a bare file name without its folder is not counted, so counts are a floor.
- `scripts/` and `.github/` count as code readers, since experiment scripts read lab files.
- Run records are recognized by folder (evidence, exp, v2, steering, lab song runs) and by words in the name
  (protocol, record, amendment, deviation, trigger, ruling, order, manifest, disclosure, commands, certificate,
  readiness, freeze).
- The owner rule "no deletion before X06" is read as: no file leaves git history or research/paper before X06; a
  deletion from main keeps the bytes on research/paper (PM direction 2026-12-12).
