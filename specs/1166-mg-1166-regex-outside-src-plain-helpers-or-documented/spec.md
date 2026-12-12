# Feature Specification: Regex outside src: plain helpers or documented exceptions

**Feature Branch**: `round8/specs-s45` (spec folder `specs/1166-mg-1166-regex-outside-src-plain-helpers-or-documented`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1166 (engineering allocation draft alloc-eng.md, research B15 "plain-string parsing in docs/lab-reading
checkers"; priority P1; batch S4). Scope as drafted: extends MG-1032 (src) to tools/, tests/ and cmake/: replace pattern
matching with named plain functions (starts-with, split, exact match); each retained pattern gets a plain-English
comment and an example. Baseline on round8/integ: 2,658 lines using the pattern library or the CMake pattern keywords
(std::regex, MATCHES, REGEX) across src, tools, tests and cmake. Acceptance as drafted: `governance.regex_budget`:
pattern uses outside an allowlist = 0; the allowlist size is reported and never grows; every allowlist entry has a
comment and an example input. Every check that reads docs/lab is documented in English (what it reads, what fails).
Guard: the 23 registration paths stay byte-identical; the tools/ledger/repath.cpp list is not edited, even path-only.
Predecessors: MG-1032 (simple-id checks without regex and retained-regex bounds in src; amended so its retained list
follows this feature's rules), MG-1028 (dead-code removal and renames of repo_check checks). Research input (research/paper
`docs/lab/research-review-audit/rp-227/`, input files, not ledger edges): 10 engineering-owned Python files under
`docs/lab/eng-support/tools/` with 109 pattern call sites (check_opportunities.py 13, rp166_gate_profile.py 16,
rp167_check.py 8, rp167_mine.py 18, rp169_report.py 3, rp170_golden_churn.py 8, rp173_trace.py 28, rp174_layout.py 1,
rp174_replay.py 2, rp174_validate.py 12), routed here where the checker reads docs/lab, otherwise to engineering's
MG-1099 map; RP-227's replacement tables give the "in words / plain replacement / planted pass / planted fail" form.
Owner basis (2026-12-10 18:11 EST): the repository must need only English and basic programming skills, with no regex
knowledge.

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: What counts as one pattern use for the budget? → A: In C++ each construction of or call on the standard pattern
  library (regex objects, match, search, replace); in CMake each `MATCHES` test and each `REGEX` argument of `string`,
  `list(FILTER ...)` and `file(STRINGS ...)`; in Python each call on the `re` module. Lines that are only comments, and
  pattern text inside test data or expected output, do not count.
- Q: Where is the allowlist kept and how is an entry identified? → A: One tab-separated file
  `tools/repo_check/regex-allowlist.tsv` with a first line `size N` and columns `path function comment example`; an
  entry is identified by file and enclosing function (or CMake function/macro, or "top level"), not by line number, so
  unrelated edits do not break it.
- Q: How are the checks that read docs/lab found and where is their English description kept? → A: The list comes from
  MG-1006's docs-read trace; each such check carries a short header comment (what it reads, what fails) and one row in
  a maintained list `tools/repo_check/docs-lab-readers.md`; the budget check fails when a traced reader has no row.
- Q: Does the budget check also scan the eng-support Python tools? → A: Yes. `docs/lab/eng-support/tools/*.py` is in the
  scanned set under the same allowlist rules; the tools that do not read docs/lab are listed in the report as routed to
  MG-1099 and are temporarily allowlisted with the reason "MG-1099" until that feature converts or retires them.
- Q: Where do the named plain text steps live? → A: In one small Qt-free shared library usable from src (through
  MG-1032), tools and tests, each step with a one-line comment and unit tests; the eng-support Python tools use plain
  string methods inline and add no new Python file.

## User Scenarios & Testing *(mandatory)*

The users are a contributor with basic programming skills reading a check or tool, and the reviewer who must know what a
docs/lab-reading check reads and when it fails.

### User Story 1 - Checks read text with plain named steps (Priority: P1)

A contributor opens a check in tools/, tests/ or cmake/ and sees named plain steps (starts with, ends with, split on a
character, all digits, exact match, is one of a list) instead of patterns, with the same verdicts as before.

**Why this priority**: the bulk of the 2,658-line baseline is outside src; this is where the owner's readability rule
bites.

**Independent Test**: for each converted check, run it on its planted pass and fail inputs before and after; verdicts
and output are identical.

**Acceptance Scenarios**:

1. **Given** a converted check, **When** it runs on its planted inputs, **Then** its verdicts and output match the
   pre-conversion run byte for byte.
2. **Given** the converted files, **When** `governance.regex_budget` runs, **Then** pattern uses outside the allowlist
   are 0.
3. **Given** a planted new pattern use in a tools/ file not on the allowlist, **Then** the check fails and names the
   file and line.

---

### User Story 2 - The few kept patterns are explained (Priority: P1)

Where a pattern is genuinely simpler than plain steps, it stays on an allowlist with a plain-English comment beside it
saying what it accepts and one example input, and the allowlist can only shrink.

**Why this priority**: some uses (for example CMake's own filters) cannot be removed; the reader still needs words.

**Independent Test**: every allowlist entry has a comment and an example; adding an entry fails the check.

**Acceptance Scenarios**:

1. **Given** the allowlist, **Then** the check reports its size and every entry has a comment in words and an example
   input that the pattern accepts.
2. **Given** an allowlist with one more entry than the recorded size, **Then** the check fails ("allowlist grew").
3. **Given** an allowlist entry whose comment or example is missing, **Then** the check fails and names it.

---

### User Story 3 - Checks that read docs/lab are described in English (Priority: P2)

Each check or tool that reads files under docs/lab has an English description (what it reads, what makes it fail),
and the engineering-owned docs/lab Python tools that read docs/lab use plain string steps (RP-227's 109 sites in 10
files, where the tool reads docs/lab).

**Why this priority**: research and the owner read these checks' failures; RP-227 and B15 asked for plain reading.

**Independent Test**: list every check that reads docs/lab; each has a description; each converted eng-support tool
gives the same output on its planted inputs before and after.

**Acceptance Scenarios**:

1. **Given** the list of docs/lab-reading checks, **Then** each has a description stating what it reads and what fails.
2. **Given** a converted eng-support tool, **When** run with `python -I` on its planted inputs, **Then** its output is
   identical before and after.
3. **Given** an eng-support tool that does not read docs/lab, **Then** it is listed as routed to MG-1099, not changed
   here.

### Edge Cases

- Pattern text inside test data, fixtures or expected-output strings is data, not a use; the check counts only calls
  and keywords that match text at run time.
- CMake list filters and string commands that need a pattern argument: rewritten with plain list/string operations
  where CMake has them, otherwise allowlisted with a comment and example.
- Generated files and third-party code (for example vendored sources) are excluded by a listed path rule.
- Frozen scripts whose bytes are pinned by a record stay unchanged and are listed as frozen, not allowlisted.
- The 23 registration paths and the repath.cpp list are never touched, even when they contain a pattern use.
- A plain replacement that would change behaviour on some input: the planted cases must include that input; a
  difference fails the conversion.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Pattern uses in tools/, tests/ and cmake/ (and src/ through MG-1032) MUST be replaced by named plain
  text steps, except entries on the allowlist.
- **FR-002**: The project MUST provide one shared set of named plain text steps (starts with, ends with, split on a
  character, trim, all digits, all hex, exact match, is one of) used by the converted code, each with a one-line
  comment and tests.
- **FR-003**: Each allowlist entry MUST name the file and the use, a plain-English comment of what it accepts, and one
  example input it accepts.
- **FR-004**: `governance.regex_budget` (run as `mg_repo_check regex-budget`) MUST fail on any pattern use outside the
  allowlist, on an allowlist whose row count differs from its `size N` line or whose N is larger than the N on the
  merge base (the recorded size; a commit may lower N, never raise it; a planted tree with no history passes it as
  `--base-size N`), and on an entry missing its comment or example;
  it MUST report the allowlist size. It exits 0 with no findings, 1 with findings and 2 on a bad option or an
  unreadable allowlist, and finishes in under 30 seconds.
- **FR-005**: Every converted check MUST give identical verdicts and output on planted pass and fail inputs before and
  after the conversion. The planted inputs MUST include each input on which the plain replacement could behave
  differently from the pattern (for example an empty string, a trailing separator, mixed case). Each conversion is
  recorded in the feature's `evidence/conversions.tsv` (path, sites, planted inputs, output sha256 before and after).
- **FR-006**: Every check or tool that reads docs/lab MUST have an English description of what it reads and what makes
  it fail, kept beside the check.
- **FR-007**: The engineering-owned eng-support Python tools that read docs/lab MUST use plain string steps; tools that
  do not read docs/lab are not changed here: they are routed to MG-1099 and their uses are allowlisted under FR-014.
- **FR-008**: The 23 registration paths MUST stay byte-identical and the repath.cpp registration list MUST NOT be
  edited.
- **FR-009**: Frozen or pinned scripts MUST NOT be edited; they are listed as frozen in the check's report. The
  generated, vendored and frozen paths the check skips are held in one plain list
  `tools/repo_check/regex-skip-paths.txt` (`path<TAB>reason`, reason `generated`, `vendored` or `frozen`); a listed path
  that does not exist fails the check. The eng-support tools are checked against every `*frozen.json` before editing.
- **FR-010**: The check MUST have planted fixtures: a new pattern use, a grown allowlist, an entry without a comment,
  an entry without an example, and a pattern string inside test data (passes).

- **FR-011**: A pattern use MUST be counted as: each C++ construction of or call on the standard pattern library; each
  CMake `MATCHES` test and `REGEX` argument of `string`, `list(FILTER ...)` and `file(STRINGS ...)`; each Python call on
  the `re` module; comment-only lines and pattern text inside test data MUST NOT count. Test data means files under any
  `fixtures/` or `planted/` folder and files whose name contains `.expected`. A CMake `MATCHES` whose capture groups
  (`CMAKE_MATCH_<n>`) are read afterwards MAY be allowlisted. The baseline count is re-taken with this rule before any
  conversion and recorded in `evidence/baseline.txt`.
- **FR-012**: The allowlist MUST be the single file `tools/repo_check/regex-allowlist.tsv` with first line `size N` and
  columns `path function comment example`, entries identified by file and enclosing function. For an entry routed to
  MG-1099 (FR-014) the comment starts with `MG-1099:` followed by what the use accepts in words, and the example is
  still required.
- **FR-013**: Docs/lab-reading checks MUST be the set found by MG-1006's docs-read trace, each with a header comment and
  a row in `tools/repo_check/docs-lab-readers.md`; a traced reader without a row MUST fail the budget check.
- **FR-014**: `docs/lab/eng-support/tools/*.py` MUST be scanned; tools routed to MG-1099 MAY be allowlisted only with the
  reason "MG-1099".
- **FR-015**: The plain text steps MUST live in one Qt-free shared library usable from src, tools and tests
  (`include/midigenesis/core/plain_text.h` in mg_core, beside MG-1032's simple ids); no new Python file is added.

### Key Entities

- **Plain text step**: a named function, its plain description, and its tests.
- **Allowlist entry**: file, use, plain comment, example input.
- **Conversion record**: file, sites converted, planted inputs, before/after output hashes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 pattern uses outside the allowlist in tools/, tests/, cmake/ and the eng-support tools, and in src/
  once MG-1032 has landed (until then src/ uses are listed in the report as owned by MG-1032 and do not fail).
- **SC-002**: The allowlist size is reported, is below the baseline count recorded in `evidence/baseline.txt`, and
  never increases afterwards (FR-004).
- **SC-003**: 100% of allowlist entries have a comment and an example.
- **SC-004**: 100% of converted checks give identical output on their planted inputs.
- **SC-005**: 100% of docs/lab-reading checks have an English description.
- **SC-006**: 0 changed bytes in the 23 registration paths; uses inside them are reported as protected and do not fail
  the check.

## Assumptions

- MG-1032 handles src/ under the same rules; this feature adds tools/, tests/ and cmake/ and owns the shared check.
- MG-1006's docs-read trace output (its committed reader list) and RP-227's per-site table on research/paper are read as
  input files at implement time; neither is a ledger edge.
- MG-1028 has removed dead checks first, so dead code is not converted.
- The RP-227 per-site table is the input for the eng-support Python; research's own Python (b56, b104) and the
  scripts/experiments sites (MG-1170) are not in scope.
- Python under docs/lab/eng-support stays Python for now (Round 8 port list handles language); this feature changes
  only how it reads text.
