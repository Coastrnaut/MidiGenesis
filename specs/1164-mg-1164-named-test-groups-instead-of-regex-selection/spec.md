# Feature Specification: Named test groups instead of regex selection

**Feature Branch**: `round8/specs-s45` (spec folder `specs/1164-mg-1164-named-test-groups-instead-of-regex-selection`)

**Created**: 2026-12-10

**Status**: Draft

**Input**: MG-1164 (engineering allocation draft alloc-eng.md, research table B13 "plain, regex-free test commands";
priority P1; batch S4). Scope as drafted: every documented or scripted test selection uses a named test preset or a
plain CTest label (for example `ctest --preset governance-docs`, `-L tier_gate`), not `-R` patterns. Today: 4
`"name": "^(governance|docs)\\."` exclude filters and the `^tier_...$` label include filters in CMakePresets.json, `-R`
and `-E` in cmake/gate.cmake (2 each), the linux-ci and macos-ci workflows, and CLAUDE.md. Acceptance as drafted:
`governance.no_regex_test_selection`: 0 `-R`/`-E` regex arguments and 0 regex-valued preset filters in
CMakePresets.json, cmake/*.cmake, .github/workflows, CLAUDE.md and maintained docs (the waiver mechanism's exact-name
exclusion listed as the one exception); each documented group runs by preset or label name; the same test set is
selected before and after (list diff = 0). Guard: the scan excludes research docs under docs/lab (RP-227 owns them) and
every frozen or dated record (experiments-r6.md, deviations.md, rulings, preregistration text); the CLAUDE.md research
section changes only via RP-236. Predecessors: MG-1014 (tiers T0 fast, T1 gate, T2 extended, T3 release), MG-1036
(dependency-aware test selection). MG-1087 (retire obsolete checks and relabel) is amended to use these named groups.
Research input (research/paper, an input file, not a ledger edge): RP-227
`docs/lab/research-review-audit/rp-227/README.md` and `doc-patterns.tsv`: 12 typed-pattern lines in 10
engineering-owned files under docs/lab (gate-time-profile.md:161, python-check-profile.md:144 (a `grep -E` line),
source-register-validator-spec.md:85, macos.md:836 and 1070, process/stale-script-refs-rp181.md:65,
reference/guides/build.md:235, instrument-preview.md:63, visual-bridge.md:124, reference/root/CONTRIBUTING.md:32 and
60, reference/root/README.md:142); research's living docs (docs/lab/round6/prompts.md, 243 lines, and
docs/lab/paper/baseline.md, 1 line) wait for the named commands this feature provides. Owner decision 2026-12-10 ~18:42
EST (PM session, "Approve both (Rec.)"): replace the regex test commands in CLAUDE.md with named test groups; the lead
drafts the rewrite and confirms the final text with the owner in the lead session before committing. Owner basis
(2026-12-10 18:11 EST): the repository must be readable with plain English and basic programming skills, with no regex
knowledge needed.

## Clarifications

### Session 2026-12-10

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: What are the group names? → A: One label `governance_docs` on every test whose name starts with `governance.` or
  `docs.`; tier labels `tier_fast`, `tier_gate`, `tier_extended`, `tier_release` (none contained in another); one test
  preset per Release configure preset named `<configure-preset>-governance-docs` (for example
  `windows-msvc-release-governance-docs`); the existing full and core presets keep their names, and the core presets
  exclude by the `governance_docs` label (planning found no pattern filter on the full Release presets; see FR-001).
- Q: How is the `governance_docs` label kept in step with the test names? → A: The check compares, with a plain
  "starts with" test, the set of registered tests named `governance.*`/`docs.*` with the set carrying the label; any
  difference fails and is listed.
- Q: What replaces the gate's free-form feature pattern (`GATE_TEST_REGEX`)? → A: `GATE_TEST_LIST`, a file with one
  exact test name per line (blank lines and `#` comment lines ignored), or `GATE_TEST_LABEL` with one plain label;
  passing the old variable stops the gate with a message naming the replacement.
- Q: Which docs count as "maintained" for the scan? → A: Repository-root `*.md`, `docs/**` outside `docs/lab/`, the
  engineering-owned docs/lab files listed in RP-227 `doc-patterns.tsv` (the 10 files, held as a plain path list next to
  the check), and CLAUDE.md engineering sections (everything except the "Research lead" section); `specs/` folders are
  records and are not scanned.
- Q: Where is the before/after selection evidence kept? → A: One sorted test-name list per affected preset, before and
  after, written to the feature's evidence folder with a diff count per preset; the diff counts (all 0) are quoted in
  the change record.

## User Scenarios & Testing *(mandatory)*

The users are a contributor or agent who needs to run "the governance and docs tests" or one test tier, the lead who
runs gates, CI, and research, whose living docs cite test commands.

### User Story 1 - Run a test group by its name (Priority: P1)

A contributor runs the governance and docs checks, or a tier (fast, gate, extended, release), by typing one named
command, such as a test preset name or a plain label name, without writing or reading a pattern.

**Why this priority**: it is the command repeated most often in CLAUDE.md, briefs and research docs (RP-227's "most
useful single change"), and the owner's readability rule asks for it directly.

**Independent Test**: list the tests each named group selects and compare with the list the old pattern selected on
the same commit; the lists are equal.

**Acceptance Scenarios**:

1. **Given** a configured Release build, **When** the contributor runs the named governance-and-docs group, **Then**
   exactly the tests the old governance/docs pattern selected run (list diff = 0).
2. **Given** a configured Release build, **When** the contributor runs any tier group (fast, gate, extended, release)
   by name, **Then** exactly the tests the old anchored tier-label pattern selected run (list diff = 0).
3. **Given** the core test presets that today exclude governance/docs tests by a name pattern (FR-001), **When** they
   run after the change, **Then** they select the same tests as before, with the exclusion expressed by a plain label.

---

### User Story 2 - A guard that keeps patterns out of test selection (Priority: P1)

A check, `governance.no_regex_test_selection`, scans the maintained places where tests are selected and fails when a
pattern-based selection appears again, naming the file and line.

**Why this priority**: without the guard the patterns come back with the next copied command.

**Independent Test**: run the check on the repository (passes) and on planted copies of a preset file, a CMake script,
a workflow file and a maintained doc, each with one pattern selection added (each fails, naming file and line).

**Acceptance Scenarios**:

1. **Given** the repository after the change, **When** the check runs, **Then** it reports 0 pattern-based selections
   and passes.
2. **Given** a planted preset whose filter value is a pattern, **Then** the check fails and names the preset and file.
3. **Given** a planted `ctest -R <pattern>` line in a maintained doc or a workflow, **Then** the check fails and names
   the file and line.
4. **Given** the gate's waiver exclusion of exact test names, **Then** the check accepts it as the one listed exception
   and reports it as such.
5. **Given** a research doc under docs/lab outside the engineering-owned list, or a frozen or dated record, that still
   contains a pattern, **Then** the check does not scan it and the report lists the excluded paths by rule.

---

### User Story 3 - Docs and CLAUDE.md use the named commands (Priority: P2)

Every engineering-owned doc line that today asks the reader to type a pattern (the 12 RP-227 lines and the CLAUDE.md
engineering sections) is rewritten to the named command, so research can then repoint its own docs to the same names.

**Why this priority**: the docs are what people copy; the change is only useful once they read plainly.

**Independent Test**: the guard passes on the maintained docs, and a list of every rewritten line maps old command to
new command.

**Acceptance Scenarios**:

1. **Given** the 12 engineering-owned lines from RP-227 `doc-patterns.tsv`, **Then** each now names a preset or label,
   or is listed in the change record as removed because the doc is retired.
2. **Given** CLAUDE.md, **Then** the engineering sections' test commands use named groups, the research section is
   untouched (RP-236 owns it), and the new text was confirmed by the owner in the lead session before the commit.
3. **Given** a named group, **Then** a short reference (group name, what it selects in plain words, the command to run
   it) exists in one maintained doc that research can cite.

### Edge Cases

- A label name that is contained in another label name (for example `tier_gate` inside `tier_gate_extra`) would make a
  plain label select extra tests: label names used as groups must not be contained in one another, and the check
  verifies it.
- A test that carries no tier label: it is listed by the before/after comparison and stays selected exactly as before.
- Scripts that build their own selection at run time (gate feature regex `GATE_TEST_REGEX`): replaced by a named group
  or an exact list of test names read from a file; a free-form pattern variable is no longer accepted.
- The `-E` exclusion that the gate uses for waived tests: kept only as an exact-name list (each name anchored and
  escaped by the tool, never typed by a person) and reported as the listed exception.
- Frozen or dated records that show what was run that day keep their original commands.
- Research docs (round6/prompts.md with its 7 code readers and sha256 references, paper/baseline.md) are not edited by
  this feature.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The project MUST provide a named way (a test preset or a plain label) to select each group that is
  selected by a pattern today: governance-and-docs tests (the commands in CLAUDE.md and docs); core tests without
  governance/docs (the 9 core test presets with a name-pattern exclusion at this base: windows-msvc, windows-msvc-ninja,
  linux-gcc and linux-clang core debug and release, and macos-appleclang-core-release); tiers fast, gate, extended and
  release (the 12 tier presets: agent-ninja, windows-msvc and windows-msvc-ninja, one per tier). The full Release
  presets have no pattern filter at this base and keep their selection unchanged.
- **FR-002**: Each named group MUST select exactly the same tests as the pattern it replaces on the same commit
  (sorted name list diff = 0), checked on every test preset named in FR-001 that the platform can list (Windows presets
  on Windows; Linux and macOS presets from their CI jobs' `-N` listings), plus the governance-and-docs group against
  `ctest --preset windows-msvc-release -N -R "^(governance|docs)\."` captured once before the change.
- **FR-003**: Preset filters MUST use plain label or name values only: lower-case letters `a` to `z`, digits `0` to
  `9`, underscore and hyphen; any other character fails the check.
- **FR-004**: Label names used for groups MUST NOT be contained in one another, so that plain matching selects only the
  intended labels.
- **FR-005**: cmake/gate.cmake MUST select tests by named group or by an exact name list file; the free-form pattern
  argument MUST be removed; the waived-test exclusion stays an exact-name list built by the tool.
- **FR-006**: The linux-ci and macos-ci workflows (and any other workflow under .github/workflows) MUST run tests by
  preset or label name. At this base this covers macos-ci.yml's core job `-E '^(governance|docs)\.'` and its
  `grep -vE '^(governance|docs)\.'` name listing (both become the `governance_docs` label).
- **FR-007**: `governance.no_regex_test_selection` MUST scan CMakePresets.json, cmake/*.cmake, .github/workflows,
  CLAUDE.md (engineering sections) and maintained engineering docs, and fail on any `ctest -R`/`-E` with a pattern
  argument, any pattern-valued preset filter, and any `grep -E`/`-P` command a reader is asked to type, naming file and
  line. A pattern argument is any value given to `-R` or `-E` (always a pattern), or a value given to `-L` or `-LE`
  that holds a character outside the FR-003 list; a plain label such as `-L governance_docs` is allowed. The gate's
  `-E` value built at run time by the tool from exact waived names is the one listed exception.
- **FR-008**: The check MUST list the one allowed exception (the gate's exact-name waiver exclusion) and every excluded
  path with the rule that excludes it (research docs under docs/lab outside the engineering-owned list; frozen or dated
  records: experiments-r6.md, deviations.md, rulings, preregistration text).
- **FR-009**: The 12 engineering-owned doc lines from RP-227 MUST be rewritten to named commands (or the doc retired),
  with an old-to-new list in the change record.
- **FR-010**: CLAUDE.md engineering sections MUST use named groups; the text is drafted below ("Draft CLAUDE.md
  wording"); the lead commits it only after the owner confirms it in the lead session; no feature agent edits CLAUDE.md;
  the research section is not edited (its governance/docs command changes through RP-236).
- **FR-011**: One maintained reference (`docs/reference/test-groups.md`) MUST list every named group with its name, what it selects in plain words and
  the command to run it, so research can cite stable names.
- **FR-012**: The check MUST have planted failing fixtures for each scanned file kind (preset, CMake script, workflow,
  maintained doc) and a planted label-containment case.
- **FR-013**: The group names MUST be: label `governance_docs` (every test named `governance.*` or `docs.*`, no
  other), labels `tier_fast`, `tier_gate`, `tier_extended`, `tier_release`, and test presets
  `<configure-preset>-governance-docs` for each Release configure preset.
- **FR-014**: The check MUST fail when the set of tests named `governance.*`/`docs.*` (compared with "starts with")
  differs from the set carrying the `governance_docs` label, listing each difference. It reads the configured Release
  build tree given by `--build-dir` (`ctest --show-only=json-v1`); without a build tree this part is skipped and the
  report says so.
- **FR-018**: The check MUST exit 0 with no findings, 1 with findings and 2 on a bad option or unreadable input, and
  MUST finish in under 10 seconds.
- **FR-015**: The gate MUST accept `GATE_TEST_LIST` (file of exact names, one per line, blank and `#` lines ignored) or
  `GATE_TEST_LABEL` (one plain label); `GATE_TEST_REGEX` MUST stop the gate with a message naming the replacement.
- **FR-016**: "Maintained docs" for the scan MUST be repository-root `*.md`, `docs/**` outside `docs/lab/`, the 10
  engineering-owned docs/lab files from RP-227 held as a plain path list beside the check, and CLAUDE.md except its
  "Research lead" section; `specs/` folders MUST NOT be scanned.
- **FR-017**: The before/after evidence MUST be one sorted name list per affected preset before and after, with a diff
  count per preset, in the feature's evidence folder.

### Key Entities

- **Named test group**: a name (preset or label), the plain description, the command, and the tests it selects.
- **Selection comparison**: for each replaced pattern, the sorted test list before and after and the diff.
- **Exception list**: the one allowed exact-name exclusion and the excluded paths with their rules.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 0 pattern-based test selections remain in the scanned files (check output).
- **SC-002**: For every replaced pattern, the before/after test list diff is 0 on every affected preset.
- **SC-003**: The 12 RP-227 engineering-owned lines and the 4 CLAUDE.md engineering test commands of the draft below
  use named commands (old-to-new list complete, 16 rows; the CLAUDE.md rows land when the lead commits the confirmed
  text).
- **SC-004**: Each of the 4 planted fixture kinds and the label-containment case fails the check; the clean repository
  passes.
- **SC-005**: A reader can run the governance and docs tests by copying one command whose filter values use only the
  FR-003 characters (`ctest --preset windows-msvc-release-governance-docs`).

## Assumptions

- MG-1014's tier labels exist at this base (12 tier presets filter on `tier_fast`, `tier_gate`, `tier_extended`,
  `tier_release`); MG-1087's relabel uses these groups as a follow-on and is not part of this delivery; MG-1036's dependency-aware selection keeps working because it selects by name list, not pattern.
- Plain label filtering in CTest still matches substrings; FR-004 makes that equal to exact matching for the group
  labels.
- "Maintained docs" is defined in FR-016 (the RP-227 engineering-owned list plus docs outside docs/lab that are not
  records).
- Research repoints its own docs (round6/prompts.md, paper/baseline.md, CLAUDE.md research section via RP-236) after
  this feature lands; this feature does not edit them.
- No product build, runtime or ledger behaviour changes; only test selection and documentation.

## Draft CLAUDE.md wording

Drafted here only (lead brief: never edit CLAUDE.md from a feature branch). The lead shows this to the owner in the lead
session and commits it only after the owner confirms; the "Research lead" section is not touched. Line numbers are at
this spec's base.

| Line | Now | Draft |
|---|---|---|
| 83 | (`ctest -R ...`) | (by the feature's label or a file of exact test names) |
| 95-96 | After each merge run `ctest --preset windows-msvc-release -R "^(governance\|docs)\." -j 8` on main. | After each merge run `ctest --preset windows-msvc-release-governance-docs -j 8` on main. |
| 100 | plus `ctest --preset windows-msvc-release -R "^(governance\|docs)\."` | plus `ctest --preset windows-msvc-release-governance-docs` |
| 121-122 | (a) each feature's own tests (the feature regexes), (b) `^(governance\|docs)\.` | (a) each feature's own tests (its label or a file of exact test names), (b) the governance-docs group (`-L governance_docs`) |
