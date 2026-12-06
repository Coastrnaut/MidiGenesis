# Feature Specification: Claims-code alignment: usage text and header comment

**Feature Branch**: `feat/mg-674-755-checks-and-bench`

**Created**: 2026-12-05

**Status**: Draft

**Input**: User description: "MG-755 (R6-248), preamble S1. Claims-code alignment: usage text and header comment. Why: theme T32 (Claims-code alignment); informs paper reasons C18-R1, C13-R1 (inventory.md; moves no claim reason). Who: people and agents using the MidiGenesis CLI and MCP tools, and experiment runners. What must be true when done: Behaviour: usage text and header comments list what the code implements. Acceptance scenarios: the top-level usage lists every album verb the command implements (compared with albumUsage by a CLI test); the analysis.h comment states the catalogue size that a core test asserts and names the metric registry; tests named here pass. Failure that must be detectable: A usage list omits an implemented verb, or the comment's count differs from the tested size. Any of these means not done."

**Ledger scope**: Two small code statements disagree with the code: the top-level `midigenesis_ws` usage lists album verbs without `metrics`, which the album command implements and the album usage lists (RP-168 N9); the public analysis header comment says the named metric catalogue has at least 30 metrics, while it has 39 and the metric registry holds the rest (RP-168 N10). Fix both and pin them with tests. Acceptance: `ctest --preset windows-msvc-release -R "^(cli\.r6_ws_album_usage_verbs|core\.r6_metric_catalog_comment)"` passes. Predecessors MG-644, MG-651, MG-652 (all pass).

## Clarifications

### Session 2026-12-05

- Q: Does this feature change any behaviour? → A: None: text only, plus tests (FR-006).
- Q: How does the comment test work? → A: The core test reads the count from the header comment and compares it with the named catalogue's size at run time (FR-005).
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - The top-level usage lists every album verb (Priority: P1)

A person or agent runs `midigenesis_ws` with no arguments (or `--help`) to learn the commands. The album line of that top-level usage must name every album verb the `album` command accepts, so nobody concludes that `album metrics` does not exist.

**Why this priority**: The paper (C18-R1) cites the CLI surface; a usage line that hides an implemented verb is a claims-code mismatch (RP-168 N9).

**Independent Test**: `cli.r6_ws_album_usage_verbs` runs the built `midigenesis_ws`, reads the verbs of the top-level album line and the verbs of `midigenesis_ws album` (the album usage), and compares the two sets.

**Acceptance Scenarios**:

1. **Given** the built `midigenesis_ws`, **When** the test reads the top-level usage, **Then** its album line lists exactly the verbs of the album usage (show, set, add-track, sequence, check, metrics, history, export), in any order, and the test prints both lists.
2. **Given** a top-level album line that omits one verb the album usage lists (negative case, checked by the test's own comparison on a doctored copy of the text), **When** the comparison runs, **Then** it reports the missing verb by name and fails.
3. **Given** the album usage, **When** the test runs each listed verb with `--help`, **Then** every verb is accepted by the command (exit 0), so the album usage itself lists only implemented verbs.

---

### User Story 2 - The analysis header comment states the true catalogue size (Priority: P1)

A reader of the public analysis header learns how many named metrics the catalogue holds and where the other metrics live. The comment must state the exact size of the named catalogue and name the metric registry.

**Why this priority**: The paper (C13-R1) counts metrics; a header that says "at least 30" when there are 39 understates the catalogue and hides the registry (RP-168 N10).

**Independent Test**: `core.r6_metric_catalog_comment` reads the header comment, extracts the stated number and the registry name, and compares the number with the catalogue size at run time.

**Acceptance Scenarios**:

1. **Given** the public analysis header, **When** the test reads the comment on the catalogue declaration, **Then** it finds one stated count equal to the size of the named catalogue (39 today) and the words "metric registry" naming where the other metrics live.
2. **Given** a comment whose count differs from the catalogue size (negative case, checked on a doctored copy of the comment text), **When** the comparison runs, **Then** it fails naming both numbers.
3. **Given** a comment without a number or without the registry name (negative case on doctored text), **When** the test runs, **Then** it fails naming what is missing.

### Edge Cases

- The usage lines are free text: the test parses verbs from the album line by the `album verb|verb|...` form of the top-level usage and from the `midigenesis_ws album <verb>` lines of the album usage; a change of either format breaks the test loudly (no silent pass on zero verbs: zero parsed verbs is a failure).
- The catalogue grows later: the comment and the test move together; the test reads the number from the comment, it does not hard-code 39.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The top-level `midigenesis_ws` usage MUST list every album verb that the album usage lists, including `metrics`.
- **FR-002**: The test `cli.r6_ws_album_usage_verbs` MUST compare the verb set of the top-level album line with the verb set of the album usage, fail on any difference or on an empty set, and print both sets.
- **FR-003**: The same test MUST run `midigenesis_ws album <verb> --help` for every verb of the album usage and require exit 0 for each.
- **FR-004**: The comment on the named metric catalogue declaration in the public analysis header MUST state its exact size as one number (the only integer in the comment) and contain the words `metric registry` naming the home of the other metrics.
- **FR-005**: The test `core.r6_metric_catalog_comment` MUST read the header text, extract the stated number, compare it with the catalogue size, require the registry name, and fail naming the mismatch; the test checks its own comparison on doctored copies (wrong count, missing number, missing registry name).
- **FR-006**: No behaviour changes: no command, option, exit code or metric changes; only the usage text, one comment and two tests. The core stays Qt-free; offline only, zero outbound connections; test output holds usage text, verb names and numbers only (no credentials, no absolute user paths).

### Key Entities

- **Top-level usage**: the text `midigenesis_ws` prints with no arguments.
- **Album usage**: the text `midigenesis_ws album` prints with no verb.
- **Named metric catalogue**: the public list of named metrics; the **metric registry** holds every registered metric including later families.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The verb sets of the two usage texts are equal (8 verbs today) and every listed verb is accepted by the command.
- **SC-002**: The header comment's number equals the catalogue size (39 today) and the comment names the metric registry.
- **SC-003**: Each doctored negative case (missing verb, wrong count, missing number, missing registry name) is reported as a failure by the tests' own self-checks.
- **SC-004**: Both named tests pass in the Release suite; no other test changes result.

## Assumptions

- The album usage is the reference list of implemented verbs (each listed verb is also exercised with `--help`).
- Evidence: the two test logs (command, exit code, log sha256, revision) under `.autonomy/evidence/MG-755/`.
- Offline only, zero outbound connections, 0 USD.
