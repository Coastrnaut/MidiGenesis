# Feature Specification: `governance.no_round_wording` check

**Feature Branch**: `round8/specs-r1` (spec folder `specs/1185-mg-1185-governance-no-round-wording-check`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1185 (allocated from the engineering allocation draft, section F3; priority P1; kind new; batch R1).
Owner, PM session 2026-12-10 18:14/18:15 EST (remove round wording from all live files; frozen kept) and 18:11 EST
("it shouldnt expect an understanding of regex to understand, it should only require english and basic programming
skills"). Scope as drafted: "Fails on round wording in any live file outside the allow-list; starts as a no-growth
ratchet on the MG-1184 baseline and ends at zero. Plain string matching, no regex in the check's rules file. Research
B27: uses the one shared allow-list file (MG-1184/RP-233); planted pass and fail fixtures; covers docs/lab and research
Python for RP-235 acceptance." Acceptance as drafted: "planted 'round9' in a live file fails; same text in an
allow-listed path passes; final state 0 live matches". Predecessor: MG-1184 (inventory, term lists, shared allow-list,
per-area baseline). Successors: MG-1186..1195 each lower their area to 0 and must keep this check passing.

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: What does the ratchet count per area: lines, paths, or both? → A: Both. A ratchet row is
  `area<TAB>live_lines<TAB>live_paths` (distinct live (file, line) pairs and live path rows from MG-1184's inventory);
  either number above its value fails.
- Q: How are the planted fixtures run, and where does the check run? → A: Two CTest entries: `governance.no_round_wording`
  (the real tree) and `governance.no_round_wording_planted` (the planted pass/fail fixtures of FR-008 on a planted tree
  with its own allow-list and ratchet). Both are build-independent governance checks, so they run in the Release suite,
  the gate and all three CIs.
- Q: Who lowers the ratchet, and can a tool rewrite it? → A: Each rename feature lowers its own area's values in the
  same change. `mg_repo_check round-wording --lower-ratchet` may rewrite the file only to the measured lower values; it
  never raises a value, and a raised value in a commit fails the check (FR-003).

## User Scenarios & Testing *(mandatory)*

The users are the gate and CI (which must stop new round wording from landing), the rename agents (who lower counts
area by area), and research (whose docs/lab and Python rewording RP-235 is accepted by this same check).

### User Story 1 - New round wording fails the build (Priority: P1)

A change adds "round9" (or any listed word) to a live file outside the allow-list. The check fails and names the file,
line and word.

**Why this priority**: without it the renames of MG-1186..1195 would be undone by new work.

**Independent Test**: planted fail fixture (a live file with "round9") fails; planted pass fixture (the same text in an
allow-listed path) passes.

**Acceptance Scenarios**:

1. **Given** a planted live file with "see round9 notes" on line 2, **When** the check runs, **Then** it fails and
   prints the file, line 2 and the word `round9`.
2. **Given** the same text in a path covered by an allow-list row, **When** the check runs, **Then** it passes.
3. **Given** "a round-trip test" in a live file, **When** the check runs, **Then** it passes (other meaning).

---

### User Story 2 - No-growth ratchet down to zero (Priority: P1)

Until every area is clean, the check compares live counts with the committed ratchet file (per area: allowed live
lines). An area above its allowed count fails; an area below it passes and the check says the ratchet can be lowered.
The ratchet only goes down. When every area reaches 0 the ratchet file holds only zeros and the check is plain "0 live
matches".

**Why this priority**: the renames land in many features over time; the check must be useful from day one.

**Independent Test**: planted ratchet with area `tests` = 5 and a planted tree with 6 live lines there fails; with 5
passes; with 4 passes and prints "ratchet can be lowered: tests 5 -> 4".

**Acceptance Scenarios**:

1. **Given** a ratchet value 5 and 6 live lines, **When** the check runs, **Then** it fails and names the area and the
   new lines (lines not in the inventory of the ratchet's commit are listed first).
2. **Given** a commit that raises any ratchet value, **When** the check runs with the base revision, **Then** it fails
   ("ratchet values only go down").
3. **Given** every ratchet value 0 and 0 live matches, **When** the check runs, **Then** it passes and prints
   "0 live round matches".

---

### User Story 3 - Research's docs/lab and Python covered by the same check (Priority: P2)

docs/lab outside docs/lab/engineering and research's Python files are areas of the same check, with their own ratchet
rows, so RP-235's acceptance ("0 live round matches in docs/lab") is this check's area count.

**Independent Test**: a planted live match under a docs/lab research folder counts in area `docs/lab` and fails above
its ratchet; a match in a research-kept path (RP-233 row) passes.

**Acceptance Scenarios**:

1. **Given** RP-233's allow-list rows, **When** the check runs, **Then** every match they cover is kept and the
   docs/lab live count equals MG-1184's inventory count for that area.

### Edge Cases

- A file renamed in the same change: its old path is gone and its new path is checked; renames do not count as growth
  if the new path has no round word.
- The allow-list itself, the term lists and the ratchet file hold round words: they are kept by allow-list rows
  (`this-inventory`).
- An allow-list row that covers nothing is reported as `stale allow-list row: <kind> <value>` (warning; the exit code
  is unaffected) so the list shrinks over time.
- A new allow-list row needs a reason from MG-1184's published reason list (FR-005 there); adding a row to hide live
  wording in a live area is visible in review because every reason names a kept-record kind.
- An area present in the tree but missing from the ratchet file has allowed values 0.
- A base revision without the ratchet file (the change that first adds it) skips the "only goes down" rule.
- Holdout paths are never read.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: CTest MUST register `governance.no_round_wording`, which runs `mg_repo_check round-wording --check`
  (MG-1184's matching: same term lists, allow-list, other-meaning list and registration paths) over the tracked files
  and fails when any area's live line count or live path count is above its ratchet value.
- **FR-002**: The check's rules (term lists, other-meaning phrases, allow-list, ratchet) MUST be plain text files with
  one plain string or tab-separated row per line; no rules file may contain a regular expression or a wildcard.
- **FR-003**: The ratchet file `docs/lab/history-words/engineering-ratchet.tsv` MUST hold one row per area (`area<TAB>live_lines<TAB>live_paths`), start at MG-1184's
  measured live counts, and only go down: the check, given a base revision, fails when any value is higher than at the
  base or when a row added since the base holds a value above 0; `--lower-ratchet` may rewrite only values that the
  measurement shows lower, never raises a value and never adds a non-zero row. The base revision comes from the
  environment variable `MG_ROUND_RATCHET_BASE` (gates and CI set it to the merge base with main) or `--base REV`;
  when neither is given it is `HEAD`.
- **FR-004**: A failure MUST print each offending area with its count and allowed value and each live (file, line,
  word), lines in files changed against the base revision (`git diff --name-only`) first, so the author can fix them
  without running another tool.
- **FR-005**: When an area is below its ratchet value the check MUST pass and print
  `ratchet can be lowered: <area> <old> -> <new>`; when every value is 0 and nothing is live it prints
  `0 live round matches`.
- **FR-006**: The check MUST use the one shared allow-list of MG-1184 FR-005 (the union of
  `docs/lab/history-words/research-allow-list.tsv` and `engineering-allow-list.tsv`); it MUST NOT keep a second list
  of its own. Its areas are MG-1184's FR-003 areas.
- **FR-007**: The check MUST cover docs/lab (including research's Python files) as areas, so RP-235's acceptance is
  the docs/lab area count reaching 0.
- **FR-008**: Planted fixtures MUST exist and run as the separate CTest `governance.no_round_wording_planted`: a live "round9" fails, the same
  text in an allow-listed path passes, an other-meaning phrase passes, a raised ratchet value fails, a lowered count
  passes with the lower-value hint.
- **FR-009**: The final state of the feature line (after MG-1186..1195 and RP-235) MUST be every ratchet value 0;
  from then on any live match fails.
- **FR-010**: The check MUST be read-only (the one exception is `--lower-ratchet` writing the ratchet file) and MUST
  NOT read holdout paths.
- **FR-011**: Exit codes MUST be 0 on pass, 1 when an area is over its values or a ratchet value was raised, and 2 on a
  bad rules file, ratchet file (duplicate area, negative or non-integer value) or option.
- **FR-012**: The real-tree check MUST finish in under 30 seconds on the Windows machine of record.

### Key Entities

- **Ratchet row**: area, allowed live lines, allowed live paths.
- **Live match**: area, path, line, word (from MG-1184's inventory with class `live`).

## Success Criteria *(mandatory)*

- **SC-001**: The planted "round9" fixture fails and the allow-listed copy passes, every run.
- **SC-002**: On the tree at the feature's merge the check passes with ratchet values equal to the live counts measured
  by MG-1184's `--write-baseline` on that tree
  (no area above its value).
- **SC-003**: 0 regular expressions or wildcards in the check's rules files.
- **SC-004**: At the end of the feature line every ratchet value is 0 and the check prints "0 live round matches".
- **SC-005**: A raised ratchet value is refused in 100% of planted cases.

## Assumptions

- The ratchet file lives beside the shared allow-list and term lists in `docs/lab/history-words/` and is named
  `engineering-ratchet.tsv` (engineering's files are `engineering-*`); it is engineering-owned, with research editing
  only its own docs/lab row (the one stated exception to the rule that each side edits only its own files).
- The check's CTest name `governance.no_round_wording` is product-facing and allocated; its own name and command name
  are kept through allow-list `name` rows (reason `check-name`, MG-1184 FR-007).
- The base revision for the "only goes down" rule is the merge base with main in gates and CI; locally it is HEAD.
- Research's RP-233 allow-list rows are taken as published; research changes them by a new walk, as its contract says.
