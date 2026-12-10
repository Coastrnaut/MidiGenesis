# Feature Specification: MG-1119 Corpus census input (F43-D5)

**Feature Branch**: `round8/specs-wave5` (Spec Kit through analyze; implement waits for the start condition)

**Created**: 2026-12-10

**Status**: Draft (pipelined: specify, clarify, plan, checklist, tasks, analyze; no implement, no converge yet)

**Input**: User description: "MG-1119 (F43-D5) Corpus census input. Source: round8-plan.md #### MG-1119 and count-record.md section 12 id D5. Scope: tests/r6/corpus/corpus_census_check.cpp reads exp/x8-results.md (kX8, CC-002 plan counts); repoint it to topic 5 or a pinned commit. Dependencies MG-1099, MG-1113. Start after the experiments end. Acceptance: CC-002 counts identical before and after; the spec names the tests for each."

## Context

- `governance.r6_corpus_census` (`tests/governance/CMakeLists.txt`, program `corpus_census_check` in `tests/r6/corpus/corpus_census_check.cpp`) has check CC-002: it parses the X8 "Inputs" table of `docs/lab/paper/exp/x8-results.md` (`kX8`), takes the "Plan sha256 = record" column of the first row per arm and requires `claude-direct-mgl 54, claude-tools 55, local-llm 46, local-llm-tools 28` (`kExpected`). CC-003/CC-004 then check the regenerated census against the same numbers (total 183).
- The program reads no other file under `docs/lab/paper/`.
- Research's merge (MG-1121) folds `exp/x8-results.md` into a topic file (topic 5) or retires it after X06; the topic text may be reworded, which would break a table parser.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended option, a reversible agent decision reported in the hand-back.

- Q: Which of the two targets the plan allows (topic 5 or a pinned commit) does CC-002 read? → A: The pinned source, as a byte-unchanged copy under tests/fixtures. Topic 5 is research's rewritten prose and may reword the table, which would change or break the parse; the pin keeps CC-002 identical.
- Q: Where is the expected sha256 kept? → A: A constant `kX8Sha256` next to `kExpected` in `corpus_census_check.cpp`, set from the base commit's file.
- Q: How is "no read under docs/lab/paper/" proven without copying the whole corpus into a second root? → A: Two ways in the same program: (a) the X8 path is `tests/fixtures/r6_corpus_census/x8-results.md`, and a new self-check (CC-002b) asserts that no path constant in the program starts with `docs/lab/paper/`; (b) the planted-count case parses a temporary copy and requires CC-002 to fail. A full second corpus root is not built (the corpus evidence is large and local-only).
- Q: Does the skip rule change? → A: No; the copy is committed, so it is never part of the missing-local-sources skip list.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - CC-002 gives the same counts after the X8 file moves (Priority: P1)

**Independent Test**: run `governance.r6_corpus_census` before and after; CC-002 reads the same four counts.

**Acceptance Scenarios**:

1. **Given** the change, **When** the check runs, **Then** CC-002 passes with counts 54, 55, 46, 28.
2. **Given** the program's path constants, **When** CC-002b runs, **Then** none starts with `docs/lab/paper/`.

---

### User Story 2 - The X8 source is provably the recorded one (Priority: P1)

**Acceptance Scenarios**:

1. **Given** the pinned X8 source, **When** its sha256 is computed, **Then** it equals the value recorded in the program, taken from the base commit's `docs/lab/paper/exp/x8-results.md`.
2. **Given** a copy with one changed count, **When** the check runs, **Then** CC-002 fails (planted test).

### Edge Cases

- Test skip rule: with any listed recorded corpus source absent (CI, where the evidence is local only) the program prints the old skip line and exits 0. The X8 checks depend only on committed files, so they run before the skip decision: the sha256 guard, CC-002, CC-002b and the planted count case always run, and a failure among them fails the test even on a machine that then skips the corpus checks (FR-010).
- A future change of the X8 counts is a new feature with a new pin; this feature changes no number.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: CC-002 MUST read the X8 Inputs table from a byte-unchanged copy at `tests/fixtures/r6_corpus_census/x8-results.md`.
- **FR-002**: The program MUST verify the copy's sha256 against a recorded constant before parsing; a mismatch fails CC-002 with a message naming the file.
- **FR-003**: `kExpected` and the parser MUST stay unchanged; CC-002 counts MUST be identical before and after.
- **FR-004**: After the change the program MUST NOT open a path under `docs/lab/paper/`; a self-check CC-002b MUST assert that no path constant in the program starts with `docs/lab/paper/`.
- **FR-005**: The header comment MUST cite the source as `<base commit>:docs/lab/paper/exp/x8-results.md`.
- **FR-006**: A planted case MUST change one count in a temporary copy and require CC-002 to fail.
- **FR-007**: The feature MUST NOT edit any file under `docs/lab/paper/`.
- **FR-008**: The spec and tasks MUST name the test for each acceptance item.
- **FR-009**: The copy MUST be byte-exact on every checkout: add `tests/fixtures/r6_corpus_census/** -text` to `.gitattributes` (the repository uses `core.autocrlf`; the pattern of `tests/fixtures/r6_decompile_overlap/** -text`), so the sha256 guard passes on Windows, Linux and macOS alike.
- **FR-010**: The sha256 guard, CC-002, CC-002b and the planted count case MUST run before the missing-local-sources skip decision, so CI (which skips the corpus checks) still runs them; the skip line and its exit code stay unchanged when they pass.

### Test map

| Acceptance item | Test |
|---|---|
| CC-002 counts identical (SC-001) | `governance.r6_corpus_census` (CC-002, CC-003, CC-004) |
| Pinned source (SC-002) | `governance.r6_corpus_census` sha256 guard plus the new planted case inside the same program |
| No paper read (SC-003) | `governance.r6_corpus_census` new self-check CC-002b (no path constant under `docs/lab/paper/`) |

### Key Entities

- **X8 copy**: `tests/fixtures/r6_corpus_census/x8-results.md`, bytes of the base commit's file; sha256 recorded in the program.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: CC-002 reads 54, 55, 46, 28 (183) before and after.
- **SC-002**: the copy's sha256 equals the recorded constant; 1 of 1 planted count change fails CC-002.
- **SC-003**: 0 opens under `docs/lab/paper/`.

## Assumptions

- MG-1113 is recorded first; the census file `docs/lab/engineering/rounds/round6/results/corpus-census.json` and the tuning prompts follow MG-1112/MG-1113 relocations in those features, not here.
- Ledger binding and status for Round 8 ids live on `round8/integ`; this spec edits no ledger.
