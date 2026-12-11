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
- **FR-004**: `governance.regex_budget` MUST fail on any pattern use outside the allowlist, on an allowlist larger than
  its recorded size, and on an entry missing its comment or example; it MUST report the allowlist size.
- **FR-005**: Every converted check MUST give identical verdicts and output on planted pass and fail inputs before and
  after the conversion.
- **FR-006**: Every check or tool that reads docs/lab MUST have an English description of what it reads and what makes
  it fail, kept beside the check.
- **FR-007**: The engineering-owned eng-support Python tools that read docs/lab MUST use plain string steps; tools that
  do not read docs/lab are listed and routed to MG-1099.
- **FR-008**: The 23 registration paths MUST stay byte-identical and the repath.cpp registration list MUST NOT be
  edited.
- **FR-009**: Frozen or pinned scripts MUST NOT be edited; they are listed as frozen in the check's report.
- **FR-010**: The check MUST have planted fixtures: a new pattern use, a grown allowlist, an entry without a comment,
  an entry without an example, and a pattern string inside test data (passes).

### Key Entities

- **Plain text step**: a named function, its plain description, and its tests.
- **Allowlist entry**: file, use, plain comment, example input.
- **Conversion record**: file, sites converted, planted inputs, before/after output hashes.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 pattern uses outside the allowlist in tools/, tests/, cmake/ and src/.
- **SC-002**: The allowlist size is reported, is below the baseline count, and never increases afterwards.
- **SC-003**: 100% of allowlist entries have a comment and an example.
- **SC-004**: 100% of converted checks give identical output on their planted inputs.
- **SC-005**: 100% of docs/lab-reading checks have an English description.
- **SC-006**: 0 changed bytes in the 23 registration paths.

## Assumptions

- MG-1032 handles src/ under the same rules; this feature adds tools/, tests/ and cmake/ and owns the shared check.
- MG-1028 has removed dead checks first, so dead code is not converted.
- The RP-227 per-site table is the input for the eng-support Python; research's own Python (b56, b104) and the
  scripts/experiments sites (MG-1170) are not in scope.
- Python under docs/lab/eng-support stays Python for now (Round 8 port list handles language); this feature changes
  only how it reads text.
