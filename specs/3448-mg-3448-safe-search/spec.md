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

### Session 2026-12-12 (second, after the code review)

These answers replace the first session's. The review found that the first version read ignored files too, and API key
files lie in the main checkout's root.

- Q: Which files are searched? → A: Only files git tracks, taken from git's own list, in every mode. Run logs, build
  output and everything else that is untracked or ignored cannot be searched with this command.
- Q: What if a key file were ever tracked? → A: The key-file names of `.gitignore` are left out on top of that. A test
  fails when `.gitignore` gets a key-file name that the search does not know.
- Q: Which paths count as holdout? → A: Every path with a folder or file name that contains "holdout", in any spelling:
  capitals, and signs between the letters (`Hold-Out`, `hold_out`), make no difference. This is stricter than needed; a
  harmless file may be left out, and the count shows it.
- Q: Which are the public exceptions? → A: Three source files, by their exact path: `src/analysis/corpus_holdout.cpp`,
  `tools/repo_check/checks/holdout_seal.h`, `tools/repo_check/checks/holdout_sealed.cpp`. Spec folders with the word in
  their name are left out; this feature's own folder was renamed for that reason.
- Q: Is "no match" an error exit? → A: It is exit 1 with `no match in <n> files`, as MG-1851 asks, so one command serves
  both features. Exit 2 stays for "nothing searched" and refusals.
- Q: How is the search text given? → A: As `search PATTERN` (MG-1851), or with `--text` when it starts with a dash. It is
  plain text, never a regular expression (owner 2026-12-10).
- Q: Are left-out paths named? → A: No, only counted.
- Q: Which folder may `--root` name? → A: Only the top folder of a checkout of this repository, recognised by the
  repository's first commit in its history. A checkout without the full history is refused.
- Q: What happens to links, binary, missing and unreadable files? → A: They are not followed or searched, and they count
  as skipped.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Search without ever touching a holdout path (Priority: P1) [AC-1, AC-2]

An agent searches the tracked files for a text or a file name with one command. Matches outside holdout paths are
listed; holdout files and key files are never opened, and the person did not have to exclude anything.

**Why this priority**: a single forgotten exclusion breaks the seal.

**Independent Test**: CTest `governance.repo_search_selftest` on planted temporary trees.

**Acceptance Scenarios**:

1. **Given** a planted tree with the same text in `docs/a.txt` and in `docs/holdout/b.txt`, **When** the helper searches
   for that text, **Then** it lists only `docs/a.txt` with the line number, and the record of opened files holds nothing
   below `docs/holdout`.
2. **Given** planted tracked paths with the word in a folder name, a file name, capitals, with signs between the letters
   and in a copy such as `out/<sealed name>-copy`, **When** the helper searches by text and by name, **Then** none of them
   is listed or opened, and the count names how many were left out.
3. **Given** a start folder or root with the word in its path, **When** the helper is started, **Then** it refuses with a
   reason, exit 2, and reads nothing.
4. **Given** planted key files with made-up content, one ignored and one tracked by force, **When** the helper searches
   for that content or name, **Then** neither is listed or opened.
5. **Given** an untracked file with the text, **When** the helper searches, **Then** the file is not opened and the answer
   says that untracked files were not searched.

---

### User Story 2 - An empty result is trustworthy (Priority: P1) [AC-2]

An agent searches one subfolder and gets no match. The answer says how many files were searched, so "no match" cannot
be confused with "nothing was searched".

**Why this priority**: the pattern trap produced wrong "not found" conclusions.

**Independent Test**: the same CTest.

**Acceptance Scenarios**:

1. **Given** a planted tree with a matching file in `src/sub`, **When** the helper searches with the start folder `src`
   or `src/sub`, **Then** the file is listed in both cases.
2. **Given** a text that occurs nowhere, **When** the helper searches, **Then** it says `no match in <n> files` with n
   above 0, then what was not searched, and exits 1.
3. **Given** a start folder without any tracked file, **When** the helper searches, **Then** it exits 2 with
   `nothing searched`, never with "no match".
4. **Given** `--name` with a folder in it (`docs/a`), **When** the helper starts, **Then** it says that `--name` takes a
   file name and that the folder belongs to `--under`, and exits 2. A name that only folders have is reported in a note.

### Edge Cases

- A binary file: its name can match, its content is not searched, and the summary counts it as skipped.
- A link to another folder: not followed, so a link cannot lead into a holdout folder.
- A file that cannot be read: named in a warning and counted; the search goes on.
- A tracked file that is missing on disk: counted as skipped for a text search.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: One command MUST search the repository's tracked files by text or by file name, from the root or a given
  start folder. The file list MUST come from git in every mode; a list given by the caller is refused.
- **FR-002**: Every path with a folder or file name that contains `holdout` in any spelling (capitals, signs between the
  letters) MUST be left out before anything below it is opened. The only exceptions are the three exact paths listed
  under Clarifications.
- **FR-003**: Files with a key-file name of `.gitignore` MUST be left out even when they are tracked.
- **FR-004**: Both exclusions MUST be built in: no option switches them off and no pattern has to be typed.
- **FR-005**: A start folder or root with a holdout name in its path, a start folder outside the repository, a root that
  cannot be resolved and a root that is not the top folder of a checkout of this repository MUST be refused before any
  file is read.
- **FR-006**: The search text MUST be plain text, with an option to ignore letter case.
- **FR-007**: Each text match MUST be printed as `path:line:text`, each name match as `path`, sorted by path.
- **FR-008**: After the matches the answer MUST give the number of matches and of files searched, and a line that starts
  with `not searched:` and names untracked and ignored files, the skipped files, and the holdout paths and key files left
  out (the last three as counts only).
- **FR-009**: The exit code MUST be 0 with matches, 1 with `no match`, and 2 when nothing was searched or the request was
  refused.
- **FR-010**: The tests MUST use planted temporary trees and made-up content only and MUST prove from a record of opened
  files that no left-out path was touched.
- **FR-011**: `--name` with a folder in it MUST be refused with a sentence that names `--under`; a name that folders also
  have MUST be reported in a note.

### Key Entities

- **Search request**: text or name, start folder, letter-case option.
- **Search result**: sorted matches and the summary counts.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: In the planted trees 0 excluded paths are opened or printed, and 100% of the matches outside them
  are listed.
- **SC-002**: A search that covered no file never reports "no match".
- **SC-003**: A text search from the repository root (about 25,000 tracked files) ends in under 60 seconds on the development machine.

## Assumptions

- MG-1851 AC-1 describes the same command. This feature builds it; MG-1851 names another test
  (`repo_check.search_prunes_holdout`), and its planted cases are those of `governance.repo_search_selftest`.
- The helper is for people and agents working in the repository; it is not part of the product and is not installed.
- Existing checks and scripts keep their own file lists; moving them to the helper is not part of this feature.
- Telling agents to use the helper (CLAUDE.md, briefs) is the lead's edit after the merge.
