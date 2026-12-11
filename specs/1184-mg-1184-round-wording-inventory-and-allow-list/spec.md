# Feature Specification: Round-wording inventory and allow-list

**Feature Branch**: `round8/specs-r1` (spec folder `specs/1184-mg-1184-round-wording-inventory-and-allow-list`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1184 (allocated from the engineering allocation draft, section F3 "Remove rounds from live files"; priority
P1; kind new; batch R1). Owner, PM session 2026-12-10 18:14 EST: "its needs to remove all mentions of rounds and things
from tests and source code and documentation. we dont work in rounds anymore, its just current engineering work and the
feature backlog"; 18:15 EST "All live files; frozen kept (Rec.)"; 18:22 EST "Keep them, allow-listed (Rec.)" (the
literature review-round files, the repath-protected docs/lab/round6 files and every `*frozen.json`). Scope as drafted:
"`mg_repo_check round-wording --inventory`: every live match (area, file, line, kind: test name, label, folder,
identifier, CMake, preset, script, doc) and a reviewed allow-list of frozen paths. One allow-list file shared with
research RP-233; rows need path and reason; registration paths are read from mg_ledger, never edited." Acceptance as
drafted: "inventory TSV row count equals the plain grep count; every allow-list entry names its reason (registration
path, dated block, gated spec, frozen record)". Predecessors: G-R8-1 recorded; research RP-233 (rounds inventory and
allow-list for docs/lab, research/paper `docs/lab/research-review-audit/rp-233/`: `terms.txt` with 27 words,
`allow-list.tsv` with columns `kind value reason`, contract `specs/rp-233-remove-rounds-1-inventory/contracts/allow-list.md`).
Successors: MG-1185 (the check and its ratchet) and MG-1186..1195 (the renames by area).

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Where does the one allow-list shared with research live, and who edits which rows? → A: One folder
  `docs/lab/history-words/` holds the shared files (on research/paper d797758c1). Research owns `README.md`,
  `research-terms.txt` (its 27 whole words) and `research-allow-list.tsv` (RP-233 format, rows for docs/lab outside
  docs/lab/engineering; a new research walk replaces that file). Engineering owns the files named `engineering-*`:
  `engineering-allow-list.tsv` (same format, every other row), `engineering-joined-terms.txt`,
  `engineering-other-meanings.txt` and MG-1185's `engineering-ratchet.tsv`. Neither side edits the other's files. The
  allow-list in force is the union of the two allow-list files. The folder name carries no round word.
- Q: How does a `name` row (a bare string, not a path) still name a path and a reason? → A: A `name` row is valid only
  when its value is the last part of the path of a `file` or `folder` row in the same file; the inventory checks this
  and refuses a `name` row with no such path. The format stays RP-233's three columns.
- Q: What do the command's options, outputs and exit codes look like? → A: `--inventory` prints the table to standard
  output or to `--out FILE`; `--summary` and `--write-baseline FILE` as in FR-008; `--allow-list FILE` and
  `--root DIR` override the defaults for planted trees. Exit 0 when the run completes (live matches are not a failure
  here; MG-1185 fails on them), 2 on a bad allow-list, term file or option.

## User Scenarios & Testing *(mandatory)*

The users are the engineering lead and the rename agents of MG-1186..1195, who need one trusted list of every place a
live file still says "round", and research, which shares the same allow-list for docs/lab.

### User Story 1 - List every live round mention (Priority: P1)

The lead runs the inventory command on a checkout. It prints one row per matching line and one row per matching path,
each with its area, file, line, kind, matched word, class (`live`, `kept`, `other-meaning`) and reason. A person can
check the result with one plain `git grep` line that gives the same count.

**Why this priority**: every later rename feature and the MG-1185 ratchet start from this list and its counts.

**Independent Test**: on a planted tree with known matches (live, allow-listed, other-meaning, joined names such as
`r6_x`, and path matches), the inventory gives exactly the planted rows; on the real tree its row count equals the
documented plain grep count.

**Acceptance Scenarios**:

1. **Given** a planted file with "Round 6" on line 3, **When** the inventory runs, **Then** one row names that file,
   line 3, word `round`, class `live`.
2. **Given** a planted file named `tests/r6_x.cmake`, **When** the inventory runs, **Then** one path row (line 0) names
   it with kind `file-name` and class `live`.
3. **Given** the real tree, **When** the inventory runs, **Then** its line-row count equals the count printed by the
   recount command written in the spec folder's quickstart, and its path-row count equals the path recount.
4. **Given** a line "use a round-trip test", **When** the inventory runs, **Then** the row has class `other-meaning`.

---

### User Story 2 - One shared allow-list with a reason on every row (Priority: P1)

Engineering and research keep one allow-list file. Each row names a path (a file, or a folder ending in `/`) or a kept
name, and a reason. The inventory marks a match `kept` only when a row covers it.

**Why this priority**: the owner kept frozen and registered records ("frozen kept"); without a reviewed list the
renames could touch them or the check could never reach zero.

**Independent Test**: a planted allow-list with one row lacking a reason, one unknown reason and one duplicate row is
refused with one message per problem; a valid list marks exactly the covered matches `kept`.

**Acceptance Scenarios**:

1. **Given** an allow-list row with an empty reason, **When** the inventory runs, **Then** it stops with exit code 2
   and names the row.
2. **Given** the 23 registration paths read from mg_ledger, **When** the inventory runs, **Then** every one of them is
   `kept` with reason `registration` whether or not the file lists it, and no allow-list row is needed for them.
3. **Given** a research row `folder docs/lab/round7/ dated-record`, **When** the inventory runs, **Then** every match
   under that folder is `kept` with that reason.

---

### User Story 3 - A recorded baseline per area (Priority: P2)

The inventory writes a per-area summary (live lines, live files, live paths) that MG-1185 uses as its no-growth
ratchet start. The first baseline is the one recorded in this spec (section Baseline).

**Independent Test**: on the planted tree the summary counts equal the planted live rows per area.

**Acceptance Scenarios**:

1. **Given** the inventory with `--summary`, **When** it runs, **Then** it prints one line per area with live lines,
   live files and live paths, and the totals.

### Edge Cases

- Holdout: no path containing the holdout folder name is listed, opened or searched (it is not tracked; the
  command still skips any such path before reading it).
- Binary files are skipped (as `git grep -I`).
- A name joined with underscores (`r6_stats`, `round5_judge`, `governance.r7_equiv_x`) is not a whole word; the joined
  list catches it.
- Other meanings: `round(` in code, `Math.Round`/`[math]::Round(`, "round trip", "round-trip", "round-robin",
  "round robin", "round number", "round up", "round down", "rounds to", "rounding" (not a listed word).
- A line with two different words gives one row per word; the line recount counts lines, so the summary also prints
  distinct lines.
- The inventory's own term files, allow-list and spec folders contain round words: they are covered by allow-list
  rows (`this-inventory`, `gated-spec`).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_repo_check round-wording --inventory` MUST read every tracked text file of the checkout (the list
  from git, not a folder walk) and print a tab-separated table with header `area path line kind term class reason`,
  one row per (file, line, matched word) and one row per (path, matched word) where the path string itself matches
  either word list by the FR-002 rules (line `0`). Rows MUST be sorted by path, then line, then term.
- **FR-002**: A match MUST be found by plain string comparison only, ignoring upper and lower case, using two plain
  word lists and no regular expressions: (a) the whole words of `docs/lab/history-words/research-terms.txt` (`round`, `rounds`,
  `round0`..`round20`, `r5`..`r8`), where "whole word" means the characters just before and after are not letters,
  digits or underscores; (b) the joined prefixes of `docs/lab/history-words/engineering-joined-terms.txt` (`r5_`, `r6_`, `r7_`, `r8_`, `round_`, `rounds_`, `round3_`..`round8_`,
  `r8f`), matched where the character before is not a letter or digit.
- **FR-003**: Each row MUST carry an area (first path folder, or the file name for a top-level file, with `tests`
  split into its second folder as `tests/<folder>`; a file directly under `tests/` has area `tests`) and a kind from: `test-name`, `label`, `folder`, `file-name`, `identifier`, `cmake`,
  `preset`, `script`, `workflow`, `doc`, `data`. Kind rules, first match wins: path rows are `folder` when the match lies
  in a folder part and `file-name` when it lies in the last part; a line with `add_test(` or `NAME` inside a test
  registration is `test-name`; a line with `LABELS` is `label`; `CMakePresets.json` is `preset`; files under
  `.github/workflows/` are `workflow`; `.cmake` files and `CMakeLists.txt` are `cmake`; `.py`, `.ps1`, `.sh` are
  `script`; `.md` is `doc`; `.json`, `.tsv`, `.csv`, `.txt` are `data`; every other text file is `identifier`.
- **FR-004**: Each row MUST carry a class: `kept` when an allow-list row or a registration path covers it,
  `other-meaning` when the matched word lies inside an occurrence, on the same line, of a phrase from
  `docs/lab/history-words/engineering-other-meanings.txt` (one plain phrase per line, at least those of Edge Cases),
  else `live`.
- **FR-005**: The allow-list in force MUST be the union of `docs/lab/history-words/research-allow-list.tsv` (research
  RP-233) and `docs/lab/history-words/engineering-allow-list.tsv`, both in RP-233's format (`kind value reason`, kinds
  `file`, `folder`, `name`; `#` lines and the header skipped); a `name` row MUST be the last path part of a `file` or
  `folder` row in the same file; every row MUST have a non-empty value and a reason from the published reason list,
  which is the reasons named in the folder's README plus the spellings research's allow-list already uses
  (`literature-review-round`, `dated-record`, `registration`, `kept-name`, `frozen-name`, `hash-pinned`, `hash-pin`,
  `gated-spec-path`, `gated-spec`, `this-inventory`, `parked`, `dated-block`, `frozen-record`, `check-name`);
  rows lacking either, unknown reasons, unknown kinds and duplicate rows MUST stop the command with exit code 2 and one
  message per problem.
- **FR-006**: The 23 registration paths MUST be read at run time from mg_ledger's registration list through a new
  read-only `mg_ledger registration-paths` command (one path per line), never copied into the allow-list and never
  edited; they are always `kept` with reason `registration`. If that command fails or prints no path, the inventory
  MUST stop with exit code 2.
- **FR-007**: The allow-list MUST keep, at least: the registration paths (FR-006), the ledger's dated round blocks
  (`.autonomy/ledger.json`, reason `dated-block`), spec folders (`specs/`, reason `gated-spec`), frozen run and freeze
  records and every tracked `*frozen.json` (reason `frozen-record`), the literature review-round files and the
  repath-protected docs/lab/round6 files (owner 18:22), dated engineering round records under
  `docs/lab/engineering/rounds/` (reason `dated-record`, until MG-1195 moves them), the check's own names
  (`round-wording`, `no_round_wording`; kind `name`, reason `check-name`), and research's RP-233 rows unchanged.
- **FR-008**: `--summary` MUST print per area the live line count, live file count and live path count, and totals;
  `--write-baseline FILE` MUST write that summary as a tab-separated file for MG-1185.
- **FR-009**: The inventory MUST be read-only: it renames, rewrites and deletes nothing, writes only the `--out` or
  `--write-baseline` file when given, and the same checkout gives byte-identical output (FR-001 sort order).
- **FR-010**: The spec folder's quickstart MUST give the plain `git grep` recount (in words as well as the command,
  using only fixed-string options) whose line count equals the inventory's distinct line rows (all classes), and a
  plain path recount (`git ls-files` filtered by the same two word lists with fixed strings) whose count equals the
  inventory's distinct path rows.
- **FR-011**: Exit codes MUST be 0 when the run completes, whatever the live count, and 2 on a bad, missing or
  unreadable allow-list or term file, a failed registration-path read (FR-006) or a bad option; `--root DIR` and
  `--allow-list FILE` (repeatable, replacing the two defaults) MUST let tests run on planted trees.
- **FR-012**: A full-tree run on the Windows machine of record MUST finish in under 30 seconds.

### Key Entities

- **Inventory row**: area, path, line (0 for a path match), kind, term, class, reason.
- **Allow-list row**: kind (`file`, `folder`, `name`), value (a path, a folder ending in `/`, or a kept name), reason.
- **Term lists**: research's whole-word list and engineering's joined-prefix list, one plain string per line.
- **Baseline**: per area live lines, files, paths, with the commit it was taken on.

## Success Criteria *(mandatory)*

- **SC-001**: On the real tree the inventory's distinct line rows equal the plain recount exactly (difference 0), and
  its path rows equal the path recount.
- **SC-002**: 100% of allow-list rows have a value and a known reason; a planted row without a reason is refused.
- **SC-003**: All 23 registration paths are `kept` and their bytes are unchanged (`mg_ledger registration-unchanged`).
- **SC-004**: On the planted tree every planted live, kept, other-meaning and path match is reported, with 0 extra rows.
- **SC-005**: A person with no regex knowledge can read the term files and the allow-list and say why any one row is
  `kept`.

## Baseline (read-only measurement, 2026-12-10)

Taken read-only on commit `55de8ff06` (origin/round8/specs-batch3, which contains origin/round8/integ), Git Bash,
holdout excluded from every command. "Lines" are distinct (file, line) pairs where either term list matches: research's
27 whole words (`git grep -n -I -i -w -F -f terms.txt`) or the joined prefixes `r5_ r6_ r7_ r8_ round3_..round8_ r8f`
as plain substrings (`git grep -n -I -i -F -f joined.txt`), merged and de-duplicated. "Paths" are tracked paths whose
name carries a round marker. These are raw match counts before the allow-list and the other-meaning rules, so they
are an upper bound on live matches; the inventory's first run replaces them with exact live counts. `round_` and
`rounds_` (added in FR-002 after this measurement) add 64 lines in tools, src, include, scripts, cmake and .github
(`tools/ledger/round_amend6.cpp`, `tests/ledger_cpp/round_diff.cmake`, `tests/governance/r8/round_names.cmake` paths).

| Area | Lines | Files | Paths |
|---|---|---|---|
| tests | 35,290 | 2,414 | 4,133 |
| tools | 2,214 | 327 | 2 |
| src | 854 | 281 | 0 |
| include | 398 | 187 | 0 |
| scripts | 686 | 64 | 0 |
| cmake | 116 | 41 | 0 |
| .github | 31 | 4 | 0 |
| CMakePresets.json | 2 | 1 | 0 |
| CMakeLists.txt (root) | 5 | 1 | 0 |
| docs/lab/engineering (mostly dated records) | 18,273 | 602 | 0 |
| **Total of the areas above** | **57,869** | **3,922** | **4,135** |

Under tests, 195 distinct second- or third-level folders or top-level files carry a round marker (`tests/r6/*`,
`tests/r7/*`, `tests/fixtures/r6|r7|r8|round5`, `tests/governance/r6|r7|r8`, `tests/ledger_cpp/r8`,
`tests/journeys/r6`, the 22 top-level `tests/round3_*..round5_*.cmake` and `tests/r6_*.cmake` files). docs/lab outside
engineering is research's count (RP-233 walk `23c675bf`: 31,387 lines, 878 files, 201 paths, whole words only).
specs/ (allow-listed, `gated-spec`) was not counted. CTest names with a round marker: allocation figure 862, to be
re-measured with `ctest -N` at implement time.

## Assumptions

- Research's RP-233 terms and reasons are adopted as published; engineering adds the joined-prefix list and the
  reasons `dated-block`, `frozen-record` and `check-name`, which research accepted in the folder's README on
  2026-12-10 (`gated-spec` is research's own spelling).
- CTest names carrying a round marker (allocation: 862) are counted from `ctest -N` at implement time on a configured
  build; this spec records only file counts, because doc-only work runs no build.
- docs/lab outside docs/lab/engineering is research's scope (RP-233/RP-235); its counts are research's.
- MG-1184 changes no live file; the renames are MG-1186..1195.
