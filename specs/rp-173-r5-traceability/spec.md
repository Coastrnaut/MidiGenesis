# Feature Specification: RP-173 Round 5 requirement-to-test traceability

**Feature Branch**: `research/paper` (no new branch; research ledger feature RP-173)

**Created**: 2026-12-03

**Status**: Draft

**Input**: User description: "Audit origin/main. For each Round 5 feature MG-612..643 list every FR and SC and find the test that checks it (direct, indirect, none, with file:line). List src modules and CLI/MCP entry points that no test references, ranked by risk (paper claims, persistence and data integrity, user-visible). Propose at least 5 concrete tests. Doc-only research; no product changes."

## Clarifications

### Session 2026-12-03

- Q: What counts as an "assertion statement" for the direct class? → A: A line containing CHECK, REQUIRE, EXPECT, ASSERT, `assert`, `expect(`, `fail(`, `PASS_REGULAR_EXPRESSION`, `FAIL_REGULAR_EXPRESSION`, `WILL_FAIL`, `if (` followed by a failure return, or a `return 1`/`++fail` style failure counter, within 40 lines after the citation; for tests/CMakeLists.txt citations the `add_test` with a pass/fail property within 15 lines counts.
- Q: Which sources count as unreferenced CLI commands and MCP tools? → A: CLI commands are the subcommand words dispatched in src/cli/main.cpp and src/cli_ws (string literals compared against the first argument or listed in the usage text); MCP tools are dotted tool-name string literals registered in src/mcp; a command or tool counts as referenced when its name appears anywhere under tests/.
- Q: How is "top 10 untested items" ranked across requirements and modules? → A: By risk tier first (1 paper claim, 2 persistence and data integrity, 3 user-visible, 4 other), then "none" requirements before unreferenced modules within a tier, then feature id order.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Requirement-to-test table for Round 5 (Priority: P1)

The engineering lead wants to know, for every functional requirement and success criterion of the 32 Round 5 features, which test checks it and how directly, so gaps are visible before Round 6 planning and before the paper cites Round 5 behaviour.

**Why this priority**: The table is the core deliverable; the other stories build on it.

**Independent Test**: Re-running the tracing helper on the recorded commit reproduces the per-feature counts in the report; three sampled "direct" rows open at the cited file:line and show an assertion of the named behaviour.

**Acceptance Scenarios**:

1. **Given** the audited commit, **When** the helper runs, **Then** every FR-xxx and SC-xxx in each of the 32 Round 5 spec files appears exactly once with a class (direct, indirect, none) and, for direct and indirect, a test file:line.
2. **Given** the table, **When** the lead reads the summary, **Then** counts of direct, indirect and none are shown per feature and in total, and the counts sum to the number of requirements found.

---

### User Story 2 - Untested modules and entry points ranked by risk (Priority: P2)

The lead wants a list of source modules and CLI/MCP entry points that no test references, ranked so the ones behind paper claims (determinism, locks, privacy and redaction, no silent fallback, offline default) come first, then persistence and data integrity, then user-visible behaviour.

**Why this priority**: Untested code behind a paper claim is a credibility risk; untested persistence is a data-loss risk.

**Independent Test**: For three listed modules, a search of the tests tree for the module's header name and its includers finds no test reference.

**Acceptance Scenarios**:

1. **Given** the source tree at the audited commit, **When** the helper runs, **Then** each source module is marked referenced directly (a test includes its header), referenced through the include graph (a tested header includes it), or unreferenced.
2. **Given** the CLI commands and MCP tool names, **When** the helper runs, **Then** each command or tool name not found anywhere in the tests tree is listed.
3. **Given** the unreferenced list, **When** the lead reads the report, **Then** each item carries a risk tier (1 paper claim, 2 persistence and data integrity, 3 user-visible, 4 other) with a one-line reason.

---

### User Story 3 - Proposed tests (Priority: P3)

The lead wants at least five concrete test proposals that close the most important gaps, each with a name, the assertion, the fixture and acceptance criteria.

**Why this priority**: Proposals turn the audit into Round 6 backlog input.

**Independent Test**: The report lists at least five proposals; each names an FR, SC or module from the gap lists, and at least three target a "none" FR that is paper-relevant or about data integrity.

**Acceptance Scenarios**:

1. **Given** the gap lists, **When** proposals are written, **Then** each proposal has name, assertion, fixture and acceptance criteria and cites the gap it closes.

### Edge Cases

- A requirement cited in a test comment only as part of a range (for example "FR-002..FR-008" or "FR-001..005") counts as cited for every id in the range.
- A test file shared by several features (cites more than one Round 5 MG id) only counts an FR citation for a feature when that feature's MG id appears on the same line or in the nearest preceding MG-id mention.
- A spec with no FR or SC entries is reported with zero counts and a note.
- A citation in a comment that is not followed by any assertion in the following lines is downgraded from direct to indirect.
- Requirements met only by documents (docs checks, governance checks) count as indirect when a governance or docs test names the document.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The audit MUST run `git fetch` and record the full commit id of origin/main it audited; every file read MUST come from that commit.
- **FR-002**: The audit MUST extract every FR-xxx and SC-xxx definition line from the 32 Round 5 spec files (feature ids MG-612..MG-643).
- **FR-003**: Each requirement MUST be classified: **direct** = a test file attributed to the feature (by MG id in the test, its CMake comment block, or a tests/ path named in the feature's tasks.md or plan.md) either cites the requirement id (alone or in a range) with an assertion statement within 40 lines after the citation (or in a file-header coverage list of a file that asserts), or contains a distinctive term of the requirement (a backticked identifier, dotted rule or tool id, CLI word, or upper-case MGL keyword) on a line within 3 lines of an assertion statement; **indirect** = a citation without a nearby assertion, or a distinctive term present in an attributed test away from any assertion, or a distinctive term asserted only in a test not attributed to the feature; **none** = neither. Requirement ids are only matched in code files (C++, Python, CMake), never fixtures.
- **FR-004**: Each direct or indirect row MUST give one test file:line as evidence.
- **FR-005**: At least 10 direct rows, chosen across at least 5 features, MUST be verified by reading the cited lines; the result of that verification (confirmed or downgraded) MUST be recorded in the report.
- **FR-006**: The audit MUST list source modules (files under src/) that no test file includes, directly or through the include graph of tested headers, and CLI commands and MCP tool names that do not appear in the tests tree.
- **FR-007**: Each unreferenced item MUST carry a risk tier (1 paper claim, 2 persistence and data integrity, 3 user-visible, 4 other) assigned by documented keyword rules and reviewed by hand for the top items.
- **FR-008**: The report MUST propose at least 5 tests, each with name, assertion, fixture and acceptance criteria, prioritising "none" requirements that are paper-relevant or about data integrity.
- **FR-009**: The report MUST list the top 10 untested items across requirements and modules.
- **FR-010**: The audit MUST NOT change product code, tests, CMake, presets or scripts/, create MG ids, make provider calls or use the network except `git fetch`; Python MUST run with `python -I`.
- **FR-011**: The helper MUST write its full per-requirement table to a machine-readable JSON file next to the report so the counts can be re-checked.

### Key Entities

- **Requirement row**: feature id, requirement id (FR/SC), text excerpt, class, evidence file:line, note.
- **Module row**: path, reference kind (direct, include graph, none), risk tier, reason.
- **Entry point row**: kind (CLI command, MCP tool), name, defining file:line, test reference or none, risk tier.
- **Proposed test**: name, gap closed, assertion, fixture, acceptance criteria.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the FR and SC ids defined in the 32 Round 5 specs appear in the table with one class each, and per-feature counts sum to the total.
- **SC-002**: At least 10 direct rows across at least 5 features are hand-verified, and the report states how many were confirmed.
- **SC-003**: The unreferenced list covers every file under src/ and every CLI command and MCP tool name found at the audited commit, and each unreferenced item has a risk tier.
- **SC-004**: At least 5 proposed tests, at least 3 of them targeting a "none" requirement or tier-1/tier-2 module.
- **SC-005**: Re-running the helper on the recorded commit reproduces the report counts exactly.

## Assumptions

- The classification is a heuristic over test text; a citation-plus-assertion is evidence of a check but not proof that the assertion is complete. The hand verification (FR-005) bounds this.
- "Tests" means files under tests/ (C++, CMake, Python, fixtures referenced from tests/CMakeLists.txt); docs and governance checks that live in tests/ count.
- Linking through a test target is approximated by the include graph: almost every core module is linked into the core check binaries, so link-level reachability would mark everything as referenced and carry no signal.
- Feature attribution of tests uses the MG id in the test file or its CMake comment, plus test file paths named in the feature's tasks.md.
