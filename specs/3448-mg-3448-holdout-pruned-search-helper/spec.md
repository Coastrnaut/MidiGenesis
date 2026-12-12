# Feature Specification: Holdout-pruned repository search helper

**Feature Branch**: `specs/checkers-3444-2769` (spec only; ledger id MG-3448)

**Created**: 2026-12-12

**Status**: Draft

**Input**: User description: "MG-3448: tested holdout-pruned repository search helper; acceptance AC-1, AC-2 from
.autonomy/ledger.json. Fixtures are planted temp trees only."

## Background

Nobody may list, open or search the sealed holdout files. Today each person and agent writes the exclusion by hand into
every search. That failed in two ways: a search without the exclusion reaches holdout files, and the exclusion pattern
`:(exclude,icase)*holdout*`, used from a subfolder, can return nothing at all, which reads as "no match". The owner
ruled on 2026-12-12 (RP-711, option A) that the lead adds one tested helper.

## Clarifications

### Session 2026-12-12

Autonomous defaults (reversible lead decisions; nobody was asked).

- Q: Is every folder whose name contains "holdout" left out? → A: Only below `out`, where run data lives. Elsewhere the
  three exact names count, because spec folders such as `specs/974-mg-974-convert-corpus-mgl-holdout` hold public text.
- Q: Does the helper search tracked files only? → A: No, all files on disk below the start folder; run logs under `out`
  are a main reason to search. Top-level build output, `out` and agent worktrees need to be named as the start folder.
- Q: Are patterns (regular expressions) supported? → A: No, plain text only (owner 2026-12-10: no regex knowledge needed).
- Q: Is "no match" an error exit? → A: No. Exit 0 with the number of files searched; only "nothing searched" is exit 2.
- Q: Are left-out paths named in the output? → A: No, only counted, so the output itself discloses nothing.
- Q: Which `out` folder counts for the "contains holdout" rule? → A: Any folder named `out`, not only the top one, so the
  run data of an agent worktree is covered too. (Added during implementation; stricter than the first answer.)
- Q: What is a name "without its extension"? → A: The part before the first dot, so `holdout.json.bak` is left out too.
- Q: What happens to links and unreadable files? → A: They are not followed or searched, and they count as skipped.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Search without ever touching a holdout path (Priority: P1) [AC-1, AC-2]

An agent searches the repository for a text or a file name with one command. Matches outside holdout folders are
listed; holdout folders are neither entered nor opened, and the person did not have to exclude anything.

**Why this priority**: a single forgotten exclusion breaks the seal.

**Independent Test**: CTest `governance.repo_search_selftest` on planted temporary trees.

**Acceptance Scenarios**:

1. **Given** a planted tree with the same text in `docs/a.txt` and in `docs/holdout/b.txt`, **When** the helper searches
   for that text, **Then** it lists only `docs/a.txt` with the line number, and the record of opened files and listed
   folders holds nothing at or below `docs/holdout`.
2. **Given** planted folders `out/r6-holdout`, `tests/fixtures/r6/holdout` and `x/HOLDOUT`, and a planted file
   `prompts/holdout.json`, **When** the helper searches by text and by name, **Then** none of them or their contents is
   listed or opened.
3. **Given** a start folder at or below a holdout folder, **When** the helper is started there, **Then** it refuses with
   a reason, exit 2, and reads nothing.

---

### User Story 2 - An empty result is trustworthy (Priority: P1) [AC-2]

An agent searches one subfolder and gets no match. The answer says how many files were searched, so "no match" cannot
be confused with "nothing was searched".

**Why this priority**: the pattern trap produced wrong "not found" conclusions.

**Independent Test**: the same CTest.

**Acceptance Scenarios**:

1. **Given** a planted tree with a matching file in `src/sub`, **When** the helper searches with the start folder `src`
   or `src/sub`, **Then** the file is listed in both cases.
2. **Given** a text that occurs nowhere, **When** the helper searches, **Then** it says `0 matches in <n> files` with n
   above 0 and exits 0.
3. **Given** a start folder that does not exist or holds no searchable file, **When** the helper searches, **Then** it
   exits 2 with `nothing searched`, never with "0 matches".

### Edge Cases

- A binary file: its name can match, its content is not searched, and the summary counts it as skipped.
- A link to another folder: not followed, so a link cannot lead into a holdout folder.
- A file that cannot be read: named in a warning and counted; the search goes on.
- A spec folder such as `specs/649-...-holdout-...` whose name only contains the word: searched as usual.
- Build output, `out` and agent worktrees at the top level: left out by default, searched when named as start folder.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One command MUST search the repository by text or by file name, from the root or a given start folder.
- **FR-002**: The helper MUST decide about each folder by its own name before listing it, and MUST NOT list or enter a
  folder named `holdout`, `r6-holdout` or `MidiGenesis-holdout-backup`, whatever the letter case. Below the top-level
  folder `out` this covers every folder whose name contains `holdout`.
- **FR-003**: The helper MUST NOT open or list a file whose name without its extension is `holdout`.
- **FR-004**: The exclusion MUST be built in: no option switches it off and no pattern has to be typed.
- **FR-005**: A start folder at or below an excluded folder, outside the repository, or given with a name that is not
  found exactly in its parent's listing (ignoring letter case) MUST be refused before it is read. The same holds for a repository root given by hand: no part of its path may have an
  excluded name.
- **FR-006**: The search text MUST be plain text, with an option to ignore letter case.
- **FR-007**: Each text match MUST be printed as `path:line:text`, each name match as `path`, sorted by path.
- **FR-008**: The last line MUST give matches, files searched, files skipped and holdout folders or files left out (the
  count only, not their names).
- **FR-009**: The exit code MUST be 0 when the search ran, with or without matches, and 2 when nothing was searched or
  the request was refused.
- **FR-010**: The tests MUST use planted temporary trees only and MUST prove from a record of opened files and listed
  folders that no excluded path was touched.

### Key Entities

- **Search request**: text or name, start folder, letter-case option.
- **Search result**: sorted matches and the summary counts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted trees 0 excluded paths are listed, opened or printed, and 100% of the matches outside them
  are listed.
- **SC-002**: A search that covered no file never reports "0 matches".
- **SC-003**: A text search from the repository root (about 25,000 files) ends in under 60 seconds on the development machine.

## Assumptions

- The helper is for people and agents working in the repository; it is not part of the product and is not installed.
- Existing checks and scripts keep their own file lists; moving them to the helper is not part of this feature.
- Telling agents to use the helper (CLAUDE.md, briefs) is the lead's edit after the merge.
