# Feature Specification: MG-1120 Manuscript readers (F43-D6)

**Feature Branch**: `round8/specs-wave5` (Spec Kit through analyze; implement waits for the start condition)

**Created**: 2026-12-10

**Status**: Draft (pipelined: specify, clarify, plan, checklist, tasks, analyze; no implement, no converge yet)

**Input**: User description: "MG-1120 (F43-D6) Manuscript readers. Source: round8-plan.md #### MG-1120 and count-record.md section 12 id D6. Scope: tools/evidence/tables.h (kManuscriptFile) and tests/r6/paper/drift/drift.cpp (governance.r6_drift_*) read manuscript.md; its path stays, but appendices A-J move to topic 3, so both readers are re-checked against the rewritten file. Dependency MG-1099. Start after the experiments end. Acceptance: governance.r6_drift_* and the tables output pass on the rewritten manuscript; no table source left in a moved appendix; spec names the tests for each."

## Context

- `docs/lab/paper/manuscript.md` keeps its path. Research's merge map (research/paper e34ec8af3, landed by MG-1121) moves its appendices A to J (`## Appendix A. ...` to `## Appendix J. ...`) into topic 3.
- Readers of the manuscript in engineering code:
  - `tools/evidence/tables.h` `kManuscriptFile`, used as the default manuscript by `mg_evidence tables` (render, drift: `<!-- r6:table <id> ... -->` and `<!-- r6:num <id> -->` markers), by `tools/evidence/claims_commands.cpp` and by `tools/evidence/release.cpp`.
  - `tests/r6/paper/drift/drift.cpp` (`governance.r6_drift_clean`, `_planted`, `_unmarked`): reads the real manuscript read-only, needs the `## 5. Results` heading (DRF-026) and inserts a marked results section after it.
  - `governance.r6_tables_render`, `_deterministic`, `_all_outcomes` (tests/r6/experiments.cmake) run the tables output.
- At the design base (round8/integ-next) the manuscript holds 0 `r6:table`/`r6:num` markers, none of them in an appendix.

## Clarifications

### Session 2026-12-10

Autonomous run: each answer is the recommended option, a reversible agent decision reported in the hand-back.

- Q: Which manuscript do the tests run on before research's rewrite exists? → A: A fixture copy of the base manuscript with everything from `## Appendix A.` to the end removed, kept under `tests/r6/paper/drift/fixtures/` with the base SHA; the real rewritten file replaces it as input once MG-1121 lands, and both runs must pass.
- Q: Where does the topic-3 marker check look when topic 3 does not exist yet? → A: Only the manuscript's appendix sections; the topic-3 path is added by a wording note when research's map names the file.
- Q: Does the new marker check belong to C++ tooling or a CMake script? → A: C++, as a `mg_repo_check manuscript-markers` check (registered as `governance.r8_manuscript_markers`), consistent with the C++-first tooling rule.
- Q: What counts as "verdict counts equal" for the drift tests? → A: The per-case pass/fail and the counts of planted edits caught and benign edits passed, as the tests report them today.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Drift check still works on the rewritten manuscript (Priority: P1)

Reviewers rely on the drift check to catch changed numbers in the paper; after the appendices move it must still find its anchor and give the same verdicts.

**Independent Test**: run `governance.r6_drift_*` with the rewritten manuscript (research's merged text, or a fixture copy of it with appendices removed).

**Acceptance Scenarios**:

1. **Given** the rewritten manuscript, **When** `governance.r6_drift_clean`, `_planted`, `_unmarked` run, **Then** all pass with the same per-case verdict counts as on the base manuscript.
2. **Given** a manuscript without the `## 5. Results` heading, **When** the drift test runs, **Then** it fails with DRF-026 (unchanged behaviour).

---

### User Story 2 - Tables output unchanged (Priority: P1)

The tables output must render and check the same tables after the appendices move.

**Independent Test**: run `governance.r6_tables_render`, `_deterministic`, `_all_outcomes`.

**Acceptance Scenarios**:

1. **Given** the rewritten manuscript, **When** the tables tests run, **Then** they pass and the rendered table bytes equal the base output.

---

### User Story 3 - No table source left in a moved appendix (Priority: P2)

No `r6:table` or `r6:num` marker may sit in text that moves to topic 3, because the tables and drift readers read only the manuscript.

**Independent Test**: count markers in appendix sections of the base manuscript and in the moved topic-3 text.

**Acceptance Scenarios**:

1. **Given** the base manuscript, **When** markers under `## Appendix` headings are counted, **Then** the count is 0 (recorded), and after the move the topic-3 file holds 0 markers.
2. **Given** a planted fixture with a marker inside an appendix, **When** the new check runs, **Then** it fails and names the marker id.

### Edge Cases

- Research's rewrite renames or renumbers `## 5. Results`: the drift anchor follows in the same change by a wording note, with DRF-026 kept as the failure code.
- A future manuscript version adds markers to a section that later moves: the marker check fails it.
- The manuscript path itself changes: out of scope (path stays); a later id would be needed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `kManuscriptFile` MUST stay `docs/lab/paper/manuscript.md`; its readers (`tables`, `claims_commands`, `release`) MUST run unchanged on the rewritten manuscript.
- **FR-002**: `governance.r6_drift_clean`, `_planted`, `_unmarked` MUST pass on the rewritten manuscript with verdict counts equal to the base run.
- **FR-003**: `governance.r6_tables_render`, `_deterministic`, `_all_outcomes` MUST pass and the rendered tables MUST be byte-identical to the base output.
- **FR-004**: A new check MUST count `r6:table` and `r6:num` markers under `## Appendix` headings of the manuscript and in the moved topic-3 text, and fail on any (the count is 0 at the base).
- **FR-005**: The feature MUST NOT edit research-owned manuscript text; research's merge (MG-1121) supplies the rewrite.
- **FR-006**: All checks MUST run offline and read the paper only (never `out/` or the sealed holdout).
- **FR-007**: The spec and tasks MUST name the test for each acceptance item.

### Test map

| Acceptance item | Test |
|---|---|
| Drift passes on the rewrite (SC-001) | `governance.r6_drift_clean`, `governance.r6_drift_planted`, `governance.r6_drift_unmarked` |
| Tables output passes, bytes equal (SC-002) | `governance.r6_tables_render`, `governance.r6_tables_deterministic`, `governance.r6_tables_all_outcomes` |
| No table source in a moved appendix (SC-003) | new `governance.r8_manuscript_markers` (clean and planted cases) |
| Other default-path readers unchanged (SC-004) | `evidence.r7_claims`, `evidence.r7_release`, `governance.r6_release_*` (claims_commands and release.cpp use `kManuscriptFile` as default) |

### Key Entities

- **Rewritten manuscript**: `manuscript.md` without appendices A to J.
- **Table marker**: `<!-- r6:table <id> ... -->` or `<!-- r6:num <id> -->`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The three drift tests pass; verdict counts differ by 0 from the base.
- **SC-002**: The three tables tests pass; rendered bytes differ by 0.
- **SC-003**: 0 markers in appendix sections or topic-3 text; the planted case fails.
- **SC-004**: The claims and release tests pass unchanged on the change's commit.

## Assumptions

- Research's rewrite keeps `## 5. Results` in the main text.
- The base drift and tables outputs are recorded on the base commit before the rewrite lands.
- Ledger binding and status for Round 8 ids live on `round8/integ`; this spec edits no ledger.
