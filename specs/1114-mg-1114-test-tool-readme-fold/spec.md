# Feature Specification: MG-1114 Test and tool README fold (F43-C)

**Feature Branch**: `round8/specs-wave5` (Spec Kit through analyze; implement waits for the start condition)

**Created**: 2026-12-10

**Status**: Draft (pipelined: specify, clarify, plan, checklist, tasks, analyze; no implement, no converge yet)

**Input**: User description: "MG-1114 (F43-C) Test and tool README fold. Source: round8-plan.md #### MG-1114 and count-record.md section 12 id C. Scope: 45 test READMEs and 3 script/example READMEs folded into the manual testing volume (MG-1100, or the manual's Wave 0); files removed after X06. Predecessors MG-1099, MG-1100. Start after the experiments end; removal after X06. Acceptance: 0 README*/SOURCE*/NOTES* prose under tests/, scripts/, examples/; each folded section names its source path and commit; no test reads a README; spec names the tests for each."

## Context

- Count record 1 (MG-1099, 597bcf918): 45 R12 test-prose files (`README*`, `SOURCE*` under `tests/`) and 3 R14 tool-prose files (`scripts/README.md`, `scripts/experiments/README.md`, `examples/README.md`) count under the owner rule (owner 2026-12-09, "Also count tool READMEs").
- Owner answer 5 (2026-12-10 09:26 EST, PM session, verbatim): "Count after fixing (Recommended)": they fold into one manual testing volume, then count.
- MG-1100 writes the manual volumes (the testing volume is the fold target); the manual's Wave 0 is the alternative home if MG-1100 is not ready. `v2/equivalence-checklist.md` from the paper also goes to this testing volume (MG-1121 note), but its fold is MG-1121's, not this feature's.
- Two stages: fold (copy content into the testing volume with provenance) after the experiments end; removal of the source files only after X06.

## Clarifications

### Session 2026-12-10

Autonomous run (CLAUDE.md "never stop a run to ask"): each question was answered with the recommended option as a reversible agent decision, reported to the lead in the hand-back.

- Q: How is a README under `tests/` told apart as prose (folded) or test input (kept)? → A: By count record 1's written rule (MG-1099 FR-013): a `README*`/`SOURCE*`/`NOTES*` file under a folder named `fixtures`, `planted`, `expected`, `golden`, `recorded` or `data`, or one a test passes to a checker as input, is test input; every other one is prose. The implementation base currently has 66 such names under tests/, scripts/, examples/; the rule decides which are the prose set (48 at count record 1).
- Q: Is anything left at the source path between the fold and the post-X06 removal, such as a pointer stub? → A: No stub; the source files stay byte-unchanged until removal (a stub would still count and would change bytes for nothing).
- Q: CLAUDE.md says no product build or test reads `manual/`; how is the provenance of folded sections checked? → A: Split the check. CTest `governance.r8_readme_fold` reads only the tracked tree outside `manual/` (no prose left after removal, no readers, fold table complete against the source list). The section-provenance comparison (path, commit, body equal to `git show <commit>:<path>` after listed rewrites) runs as a read-only adapter in the docs CI job and the one local docs command, never as a CTest test or build step.
- Q: In what order are sections placed in the testing volume? → A: One section per source file, ordered by source path, grouped under the top-level test area (`tests/cli`, `tests/core`, `tests/r6`, ..., then `scripts/`, `examples/`).
- Q: Where is the fold table kept? → A: In this spec folder as `fold-table.tsv` (source path, commit, section anchor, rewrites, kind), so it is not a new counted document.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - One testing volume holds the test notes (Priority: P1)

An engineer looking for how a test suite works, where its fixtures come from or how to refresh them reads one testing volume of the manual instead of 48 scattered READMEs.

**Why this priority**: it is the content-preserving step; removal is only allowed after it.

**Independent Test**: for each of the 48 source files, the testing volume holds one section whose text equals the source's text (allowing only heading-level shifts and relative-link rewrites), headed with the source path and the commit it was copied from.

**Acceptance Scenarios**:

1. **Given** a source README at a recorded commit, **When** the testing volume is read, **Then** exactly one section names that path and commit, and its body matches the source apart from listed heading-level and link rewrites.
2. **Given** a SOURCE file that records provenance of a fixture (origin, licence, hash), **When** it is folded, **Then** every provenance fact (origin, licence, hash) is present verbatim in the section.

---

### User Story 2 - No test depends on a README (Priority: P1)

The owner needs the fold to be safe: no test, tool or CMake script reads a README, SOURCE or NOTES file, so removing them cannot break anything.

**Independent Test**: a search over tests, tools, cmake, scripts and CI for reads of any `README*`, `SOURCE*` or `NOTES*` path under `tests/`, `scripts/`, `examples/` finds none (fixture inputs named README that are test data are out of scope, see Edge Cases).

**Acceptance Scenarios**:

1. **Given** a test that opens a README today, **When** the feature lands, **Then** the test reads the same content from a resource file or from the testing volume path instead, and passes.
2. **Given** the change's commit, **When** the reader search runs, **Then** it reports 0 readers.

---

### User Story 3 - Sources removed after X06 (Priority: P2)

After X06, the 48 source files are removed in one wave with the owner's approval, and the count drops by 48.

**Independent Test**: on the removal commit, the count of `README*`/`SOURCE*`/`NOTES*` prose files under `tests/`, `scripts/`, `examples/` is 0, and every removed path has a section in the testing volume.

**Acceptance Scenarios**:

1. **Given** X06 is recorded and the owner approved the wave, **When** the removal commit lands, **Then** 0 such prose files remain and the recount drops by exactly the number removed.
2. **Given** X06 is not recorded, **When** the feature is checked, **Then** the source files are still present (fold only).

### Edge Cases

- A file named README under a test fixture folder that is test input (a planted document that a test feeds to a checker): out of scope (it is a test input under count record 1's rule), kept, and listed by name; it is not prose and does not count.
- A README added under `tests/` after 597bcf918: found by the same rule on the implementation base and folded too.
- A SOURCE file carrying a licence or attribution text required next to its fixture: its facts move to the testing volume and the licence obligation is checked against `THIRD_PARTY_NOTICES`; if the licence requires the notice next to the file, the file stays as a non-prose `LICENSE`/notice data file and is listed.
- The testing volume does not exist yet (MG-1100 not landed): the fold goes into the manual's Wave 0 testing page and moves with it later.
- Relative links inside a README that point to neighbour files: rewritten to repository-root paths in the folded section; each rewrite is listed.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: Every `README*`, `SOURCE*` and `NOTES*` prose file under `tests/`, `scripts/` and `examples/` on the implementation base (48 at count record 1, plus any added later) MUST get exactly one section in the manual testing volume.
- **FR-002**: Each folded section MUST name its source path and the commit it was copied from, and its body MUST match the source bytes except for listed heading-level shifts and relative-link rewrites.
- **FR-003**: Every provenance fact in a SOURCE file (origin, licence, hash, date) MUST appear verbatim in its section.
- **FR-004**: No test, tool, CMake script, script or CI step MAY read a README, SOURCE or NOTES prose file under `tests/`, `scripts/`, `examples/` after the change; any current reader MUST be switched to a resource file or removed.
- **FR-005**: The source files MUST NOT be removed before X06; after X06 they MUST be removed in one wave with the owner's approval for the wave, and the recount MUST drop by exactly the number removed.
- **FR-006**: Test-input files that happen to be named README (fixture data) MUST stay and be listed by path with the reason "test input".
- **FR-007**: The feature MUST NOT edit test behaviour: the touched suites pass unchanged before and after.
- **FR-009**: The fold MUST NOT start before the owner's Wave 0 activation of the documentation environment (CLAUDE.md, steer 11.10), because the testing volume and the provenance adapter exist only there; until then the feature stays at analyze and the sources stay unchanged.
- **FR-008**: The spec and tasks MUST name the test for each acceptance item (test map below).

### Test map

| Acceptance item | Test |
|---|---|
| 0 README/SOURCE/NOTES prose under tests/, scripts/, examples/ (SC-003) | `governance.r8_docs_count_selftest` plus the recorded recount with `mg_repo_check docs-count` on the removal commit; new CTest `governance.r8_readme_fold` (fails on any such prose file not listed as test input) |
| Fold table complete (SC-001, part 1) | `governance.r8_readme_fold` (every prose source path has exactly one fold-table row with a 40-hex commit; reads `fold-table.tsv`, never `manual/`) |
| Each folded section names source path and commit, body equal (SC-001, part 2) | the read-only fold-provenance adapter in the docs CI job (section heading with path and commit; body equals `git show <commit>:<path>` after the listed rewrites); not a CTest test (CLAUDE.md: no test reads `manual/`) |
| No test reads a README (SC-002) | `governance.r8_readme_fold` reader search over tests, tools, cmake, scripts, .github |
| Suites unchanged (SC-004) | the touched suites (for example `tests/cli/studio/docs`, `tests/cli/studio/corpus`, `tests/cli/studio/core`) |

### Key Entities

- **Fold row**: source path, commit, testing-volume section anchor, list of rewrites, kind (`prose` | `test-input`).
- **Testing volume**: the MG-1100 manual file (or Wave 0 page) that holds the sections.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 100% of the source files have exactly one section in the testing volume with path and commit.
- **SC-002**: 0 readers of a README/SOURCE/NOTES prose file under tests/, scripts/, examples/.
- **SC-003**: After the post-X06 removal, 0 such prose files remain (test-input files listed separately); the recount drops by the number removed (48 at count record 1).
- **SC-004**: The touched test suites pass before and after with no change in results.

## Assumptions

- MG-1100 decides the testing volume's file name; until then the target is named "the manual testing volume".
- The owner's wave approval for removal is given in the lead or PM session and recorded in the fold table.
- Ledger binding and status for Round 8 ids live on `round8/integ`; this spec edits no ledger.
