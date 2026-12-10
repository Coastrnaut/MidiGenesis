# Feature Specification: Capability catalog TSV per preset and platform

**Feature Branch**: `round8/mg-1005-1010-census` (group G2; spec folder `specs/1007-mg-1007-capability-catalog-tsv-per-preset`)

**Created**: 2026-12-09

**Status**: Draft

**Input**: MG-1007 (Round 8, handle F24-a, group G2, wave 1). Round 8 plan entry in
`docs/lab/engineering/rounds/round8/round8-plan.md`; master plan `round8-master-plan.md` §6 R8F24 and acceptance
R8F24-AC01 (taxonomy), R8F24-AC05 (coverage denominator), R8F24-AC06 (honesty, shared execution with R8F03-AC06).
Predecessor MG-1005 (census TSV, schema `mg.test_census/1`). Successors: MG-1014 (test tiers), MG-1033 (capability
layout moves). Files: `tests/governance/r8/catalog_*` and a catalog TSV beside the census output.

## Clarifications

### Session 2026-12-09

Autonomous run: each answer is a documented reversible default (no blocking questions).

- Q: What is matched to place a test in a capability? → A: The reviewed taxonomy table
  (`tests/governance/r8/catalog_taxonomy.tsv`) with two pattern kinds: `name:<prefix>` on the CTest name and
  `reg:<prefix>` on the first registration-chain file outside `cmake/` (checkout-relative; helpers such as
  `cmake/MidiGenesisRepoCheck.cmake` are skipped so the calling batch file is matched). A name pattern wins over a
  registration pattern; within a kind the longest prefix wins. No match is `unmapped`.
- Q: How is origin (core, r6, r7) decided? → A: From the same registration file: a path below `tests/r6/` or a
  registration file named `r6_*` is `r6`, `tests/r7/` or `r7_*` is `r7`; otherwise `core`. The taxonomy table may
  override origin per row.
- Q: Which tests are critical? → A: Those named in the reviewed critical list (`--critical FILE`, one test name per
  line) or whose census `safety_group` cell is filled by a reviewer. The tool never decides criticality itself.
- Q: What does the catalog do with a proposed removal? → A: A removal list (`--removals FILE`, lines
  `name<TAB>successor`) is checked: an `unmapped` test, or a critical test whose successor is empty or is not a test in
  the catalog, blocks the removal (defect, exit 1). The catalog never removes anything itself.
  A successor is present when a catalog row with that name exists in the same config and platform as the removed
  row; the check runs per config/platform.
- Q: Is branch or mutation coverage measured here? → A: No. This feature fixes the denominator (registrations per
  capability per preset and platform) and discloses any change against a previous catalog; measured branch and
  mutation coverage arrive with later F24 features (MG-1033 and successors).
- Q: How is a previous catalog matched to the new one? → A: By (name, config, platform). A renamed test counts as a
  drop plus an add unless a removal line names the new name as the successor of the old one; then the critical drop is
  `mapped`, not a defect.
- Q: What makes a command a retry? → A: A command argument `until-pass` or `until-pass:<n>` (CTest `--repeat`), or the
  test name in the known-flaky list (`--known-flaky FILE`, one name per line, the gate's `known-flaky.txt` format).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every test mapped to a capability, per preset and platform (Priority: P1)

R8F24-AC01: a reviewer gets one catalog row per registered test and configuration (from one or more MG-1005 census
TSVs, one per preset and platform), with capability, origin (core/r6/r7), critical flag and review state. Tests no
taxonomy row covers are `unmapped` and marked for review. A proposed removal of an unmapped test, or of a critical
test without a successor present in the catalog, is blocked.

**Why this priority**: F24 moves and consolidations (MG-1033) must not drop a critical behaviour; the map comes first.

**Independent Test**: planted census rows of core, r6 and r7 tests, a taxonomy with a name and a registration
pattern, a critical list and a removal list.

**Acceptance Scenarios**:

1. **Given** census rows registered from `tests/core/...`, `tests/r6/...` and `tests/r7/...`, **When** the catalog is
   built, **Then** each row carries origin `core`, `r6`, `r7` and the capability of its longest matching pattern.
2. **Given** a test no pattern covers, **When** the catalog is built, **Then** its capability is `unmapped` and
   needs_review is `yes`, and the summary counts it.
3. **Given** a removal list naming an unmapped test, or a critical test whose successor is missing from the catalog,
   **When** the catalog is built, **Then** the run exits 1 with `removal blocked` for that test.
4. **Given** a critical test with a successor present in the catalog, **When** the catalog is built, **Then** the
   removal is listed as `mapped` (no defect).

---

### User Story 2 - Coverage denominator with disclosed changes (Priority: P1)

R8F24-AC05: the catalog prints, per capability and per preset/platform, the number of registrations and of critical
tests (the denominator). With a previous catalog, every denominator change is listed with old and new counts, and a
critical test present before and absent now (not renamed to a mapped successor) is a defect.

**Why this priority**: consolidation must not silently shrink the denominator a coverage claim divides by.

**Independent Test**: two planted catalogs differing by one added test, one removed ordinary test and one removed
critical test.

**Acceptance Scenarios**:

1. **Given** a previous catalog, **When** the new catalog has a different count for a capability, **Then** the
   summary lists `denominator-change <capability> <config>/<platform> <old> -> <new>`.
2. **Given** a critical test in the previous catalog that is absent now and not the successor target of a removal,
   **When** the catalog is built, **Then** the run exits 1 with `critical test dropped`.

---

### User Story 3 - Honesty flags: no silent green, retry is not a pass (Priority: P2)

R8F24-AC06 (shared execution with R8F03-AC06): each row carries honesty flags read from the census: `will-fail` (result
inverted), `disabled`, `may-skip` (a skip pattern or skip return code), `retry` (named in the known-flaky list or a
command that repeats until pass). The summary counts tests that can pass only by retry separately and never adds them
to the passing denominator; flagged rows need review.

**Why this priority**: the catalog must not present an inverted, skipped or retried test as a plain pass.

**Independent Test**: planted rows with WILL_FAIL, DISABLED, a skip regex, a `--repeat until-pass` command and a
known-flaky name.

**Acceptance Scenarios**:

1. **Given** those rows, **When** the catalog is built, **Then** each has its flag and needs_review `yes`, and the
   summary prints `retry-is-not-pass=<n>` and the honest denominator without them.

### Edge Cases

- A census file with an unknown schema line is an input error (exit 2); an empty census is valid (zero rows).
- The same test name in two configurations gives two rows (one per config/platform), never merged.
- A taxonomy row with an empty capability, an unknown pattern kind or a repeated pattern is an input error.
- A removal line naming a test absent from the catalog is a defect (`unknown removal`).
- A previous catalog with another header is an input error (exit 2).
- Outputs are root-relative and contain no checkout or build path (census placeholders kept).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_repo_check capability-catalog` MUST read one or more MG-1005 census TSVs (`--census FILE`,
  repeatable) and write one catalog row per census row (name, config, platform, capability, origin, critical, flags,
  needs_review, reason).
- **FR-002**: Capability MUST come only from the reviewed taxonomy table (`--taxonomy FILE`; rows
  `pattern<TAB>capability[<TAB>origin]`, pattern `name:<prefix>` or `reg:<prefix>`), as in Clarifications; no match is
  `unmapped`.
- **FR-003**: Origin MUST be `core`, `r6` or `r7` by the Clarifications rule or the taxonomy override.
- **FR-004**: Critical MUST come only from `--critical FILE` or a filled census `safety_group`; the tool never sets it
  otherwise.
- **FR-005**: With `--removals FILE`, an unmapped test or a critical test without a successor present in the catalog
  MUST block (defect `removal blocked`, exit 1); a name absent from the catalog is `unknown removal` (exit 1).
- **FR-006**: The summary MUST list per capability and per config/platform the registrations and critical counts.
- **FR-007**: With `--previous CATALOG`, every denominator change MUST be listed with old and new counts, and a
  critical test that disappeared without being a removal's successor target MUST be a defect (`critical test
  dropped`).
- **FR-008**: Honesty flags MUST be read from the census columns (`will_fail`, `disabled`, `skip_regex`,
  `skip_return_code`, `command`) and from `--known-flaky FILE`; `retry` rows MUST be excluded from the honest
  denominator and counted as `retry-is-not-pass`.
- **FR-009**: needs_review MUST be `yes` for unmapped, flagged or critical rows with no reviewer in the census; the tool
  never writes a reviewer (Q-R8-2).
- **FR-010**: The command MUST NOT run any test; it reads listings only. Outputs deterministic and sorted.
- **FR-011**: CTest: `governance.r8_capability_catalog_selftest` (planted cases for every scenario) and
  `governance.r8_capability_catalog` (driver: the build's own listing through `test-census`, then
  `capability-catalog` with the committed taxonomy; exit 0, one catalog row per census row, deterministic).
- **FR-012**: Exit 0 no defects, 1 defects, 2 input errors.

### Key Entities

- **TaxonomyRow**: kind (`name`|`reg`), prefix, capability, optional origin.
- **CatalogRow**: name, config, platform, capability, origin, critical, flags, needs_review, reason.
- **Denominator**: capability × config/platform → registrations, critical, honest (registrations minus retry).
- **Removal**: name, successor, outcome (`mapped`, `blocked`, `unknown`).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Every census row of the slot build appears exactly once in the catalog (row counts equal).
- **SC-002**: All planted self-test cases pass (taxonomy, origin, unmapped, removal blocked and mapped, denominator
  change, critical dropped, honesty flags, retry excluded, input errors, determinism).
- **SC-003**: Two runs on the same inputs give byte-identical outputs.
- **SC-004**: No catalog output names a checkout or build path.

## Assumptions

- Census TSVs come from MG-1005 (`mg.test_census/1`); core, Linux and macOS lists come later from CI artifacts.
- The committed taxonomy is a draft for review: its rows and every flagged row are review items under Q-R8-2.
- No timing sample is taken (paid window until Sat Dec 12 23:59 EST); timing columns are passed through unchanged.
