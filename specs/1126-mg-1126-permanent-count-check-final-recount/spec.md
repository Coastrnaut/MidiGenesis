# Feature Specification: MG-1126 Permanent count check and final recount (F43-G)

**Feature Branch**: `round8/specs-wave5` (Spec Kit through analyze; implement waits for X06 and the F43 predecessors)

**Created**: 2026-12-10

**Status**: Draft (pipelined: specify, clarify, plan, checklist, tasks, analyze; no implement, no converge yet)

**Input**: User description: "MG-1126 (F43-G) Permanent count check and final recount. Source: round8-plan.md #### MG-1126 and count-record.md section 12 id G. Scope: a permanent C++ count check under tools/repo_check (a planted 40th file fails, an unknown class fails, moved or disguised prose is counted) and the final recount at or under 39. Dependencies MG-1100, MG-1112, MG-1113, MG-1114, MG-1121, MG-1122, MG-1123, MG-1124, MG-1125. Start: X06. Acceptance: R8F44-AC01/AC02; final record total at or under 39; the spec names the tests for each."

## Context

- MG-1053 built `mg_repo_check docs-count` (`tools/repo_check/checks/docs_count.cpp`). It is proven only on planted roots (`governance.r8_docs_count_selftest`, `governance.r8_docs_spec_absence_fixture`), and its header says "the live-tree count is wired by F43".
  - It counts a file as a document if it has a document extension (`.md .markdown .rst .adoc .txt .html .htm .org .tex`) or a document base name (README, LICENSE, NOTICE, CHANGELOG, CONTRIBUTING, SECURITY, CODE_OF_CONDUCT), in any folder.
  - A non-document text file whose first non-blank line is a Markdown heading is UNKNOWN, which is a defect.
  - Exemption rules are `<pattern>\t<kind>\t<reason>`, where kind is tool-config or data. A rule that matches a whole top-level folder is an input error.
  - The check never walks `.git`, build, out, `.claude/worktrees` or any `r6-holdout*` folder.
- MG-1099's counting rule v1 (`contracts/counting-rule.md`, rules R01-R99) produced count record 1:
  - 2,898 under the owner rule (rows outside `specs/` with `in_count` 1).
  - Tool config (R01 `.claude/**`, `.specify/**` except the constitution) and machine resources (R02 `.github/**`, `tools/*/data/**`; R13 any other `tests/**`) are out of the count.
  - Scope is tracked paths only.
- Master plan acceptance:
  - R8F44-AC01: 39 eligible documents pass, a 40th fails, and there is no docs-tree versus root loophole.
  - R8F44-AC02: an ordinary guide renamed into a data folder still counts or is UNKNOWN, and there is no hidden exemption.
- The live count must agree with the count records MG-1123 and MG-1125 write per wave, and the final total must be at or under 39 (record 1 section 9: exactly 39 with 0 headroom unless a lever is taken).

## Clarifications

### Session 2026-12-10

Autonomous run. Each answer below is the recommended option, recorded as a reversible agent decision and reported in the hand-back.

- Q: How does the live test pass while the waves are still landing, when the total is still far above 39? → A: It uses a ratchet. `--max` comes from `tools/repo_check/data/docs-count-max.txt`, which holds the latest count record's total. Each wave lowers it in the same commit that writes its record, and the final recount sets it to 39. The value may only go down: the test also fails if the file holds a number above the previous record's total or above 2,898.
- Q: Who produces the tracked file list, given that the tool starts no process? → A: The CTest driver script (`tests/repo_check/docs_count_live.cmake`). It lists the tracked paths with git, drops `specs/` (the owner rule counts rows outside `specs/`) and every path containing `holdout`, writes the list to the test's work folder, and passes it with `--files`. A second, non-gating run on the full list reports the spec-inclusive union.
- Q: Which definition of a document wins where MG-1053's tool and counting rule v1 differ (`.html .htm .org .tex`, CHANGELOG, SECURITY, CODE_OF_CONDUCT)? → A: MG-1053's tool, because it is wider. Counting rule v2 adopts it, and the version 2 record lists every path whose class changed.
- Q: Is removing `specs/` from the file list a loophole? → A: No. The owner rule is defined outside `specs/`, and the spec-inclusive union is reported on every run. Spec folders retire only under their own amendment (CLAUDE.md, Spec Kit section).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The live tree is counted on every gate (Priority: P1)

**Independent Test**: run the live count test on the current tree and on a planted copy with one extra guide.

**Acceptance Scenarios**:

1. **Given** the tracked tree, **When** `governance.r8_docs_count_live` runs, **Then** it prints `docs-count: <n> of max <m>` (m from the ratchet file, 39 after the final recount) and the counted list, and passes only if n <= m and there is no UNKNOWN file.
2. **Given** a planted 40th ordinary guide at the repository root or under `docs/`, **When** the count runs, **Then** it fails naming the file (AC01, no docs-tree versus root loophole).
3. **Given** a guide renamed into `tests/fixtures/` or `tools/<t>/data/` with no machine reader, or renamed to a non-document extension, **When** the count runs, **Then** it counts or is UNKNOWN and the check fails (AC02).

---

### User Story 2 - The rules are explicit and match the count record (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the live rules file, **When** it is read, **Then** every exemption names a pattern narrower than a top-level folder, a kind and a reason. No rule exempts prose that has no machine reader.
2. **Given** the latest count record, **When** the live count runs on the record's commit, **Then** its counted list equals the record's in-count rows. Any difference is printed path by path.

---

### User Story 3 - Final recount (Priority: P2)

**Acceptance Scenarios**:

1. **Given** all F43 waves have landed, **When** the final count record is written, **Then** its total is at or under 39, it lists every counted path with its owner and class, and it states the headroom.

### Edge Cases

- The `.frozen` fixture copies (MG-1124) and other test inputs that start with a Markdown heading are data only through a rule that names them and that a reader traces (MG-1006 reads.tsv). Without such a rule they are UNKNOWN.
- `specs/` folders: the owner rule counts rows outside `specs/`. The spec-inclusive union is reported but does not gate.
- Untracked files (local notes, `out/`) are never counted. The live count uses the tracked file list only.
- The holdout: no holdout path is walked or listed (the tool skips `r6-holdout*`, and the file list is filtered with `grep -iv holdout`).
- A new document added later: the live test fails at 40, so a later change must merge or remove a document first.
- A planned temporary rise (for example a paper merge that adds files before removing them): allowed only through FR-009.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The live count MUST run `mg_repo_check docs-count` on the tracked file list (`--files`, from the repository's tracked paths, with holdout paths removed) with `--max` read from `tools/repo_check/data/docs-count-max.txt` (a ratchet: the latest count record's total, only ever lowered, 39 after the final recount) and the live rules file. It is registered as CTest `governance.r8_docs_count_live` (driver `tests/repo_check/docs_count_live.cmake`) in the Release suite and runs in every gate and CI job.
- **FR-002**: The live rules file `tools/repo_check/data/docs-count-rules.tsv` MUST express counting rule v1's out-of-count classes as narrow patterns with reasons. R13 (`tests/**`) and R02 (`tools/*/data/**`) are narrowed: a prose-like file there is data only if a test or tool reads it (reads.tsv evidence). Otherwise it counts or is UNKNOWN.
- **FR-003**: The rules-file change is recorded as counting rule version 2 in a new count record, with the rule-by-rule difference from v1 and the paths whose class changed.
- **FR-004**: A planted-root test `governance.r8_docs_count_live_planted` MUST cover:
  - 39 documents pass;
  - a 40th at the root fails;
  - a 40th under `docs/` fails;
  - a guide moved into `tests/fixtures/` without a reader fails;
  - a guide renamed to `.json` with a heading fails as UNKNOWN;
  - a rule matching a whole top-level folder is an input error.
- **FR-005**: `--record <commit>` mode MUST compare the live counted list with a count record's in-count rows and print every difference.
- **FR-006**: The final count record MUST be written on the commit after the last F43 wave. Its total is at or under 39, and it lists path, owner, class and headroom.
- **FR-007**: The live test MUST start no process, open no connection and read only tracked paths (the MG-1053 constraints hold).
- **FR-008**: The spec and tasks MUST name the test for each acceptance item.
- **FR-009**: The ratchet MAY rise only in a commit that writes a new count record naming every added path, its reason and the owner's approval (verbatim, time). An example is the 7 paper files that research's merge adds and later removes (record 1 section 9). `--ratchet-prev` takes the previous value from that record. A rise without a record fails the test.

### Test map

| Acceptance item | Test |
|---|---|
| R8F44-AC01 (39 pass, 40 fails, no root loophole) | `governance.r8_docs_count_live_planted` (cases 1-3); `governance.r8_docs_count_live` on the tree |
| R8F44-AC02 (moved or disguised prose counts) | `governance.r8_docs_count_live_planted` (cases 4-5); rules narrowness check (case 6) |
| Final total at or under 39 | `governance.r8_docs_count_live` on the final commit; final count record |
| Record agreement | `mg_repo_check docs-count --record` on each wave commit (used by MG-1123, MG-1124, MG-1125) |

### Key Entities

- **Rules file**: `tools/repo_check/data/docs-count-rules.tsv`, lines `<pattern>\t<tool-config|data>\t<reason>`.
- **Count record N**: commit, rule version, counted rows (path, owner, class), total, headroom.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 planted cases behave as specified.
- **SC-002**: The live count on the final commit is at or under 39 with 0 UNKNOWN.
- **SC-003**: The live counted list equals the final record's rows: 0 differences.
- **SC-004**: The live test runs in every gate and in all three CI jobs.

## Assumptions

- The predecessors (MG-1100, MG-1112..MG-1125) have landed or their remaining rows are recorded.
- MG-1006's reads.tsv read trace exists and is current.
- Ledger binding for Round 8 lives on `round8/integ`. This spec edits no ledger.
