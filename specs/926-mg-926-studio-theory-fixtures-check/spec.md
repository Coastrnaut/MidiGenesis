# Feature Specification: studio theory fixtures check, write-manifest, check-definitions (MG-926)

**Feature Branch**: `feat/mg-924-926-theory-fixtures` (group G5a, Round 7)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-926 — `studio theory fixtures check|write-manifest|check-definitions`: port validity.py
`theory check` (manifest, file hashes, set hash, label problems, counts, regeneration of both splits),
`write-manifest` and `check-definitions` (frozen sha, sections, sources, worked examples, key worked example values)
to Qt-free C++ with the same problem strings; `check` fails on a planted byte change with the validity.py reason."

Authority: docs/lab/engineering/rounds/round7/round7-plan.md, G5a, MG-926 (predecessors MG-924, MG-925) and the plan's
common conditions.

## Clarifications

### Session 2026-12-07

Resolved by the group agent with documented, reversible defaults (autonomous run rule):

- Q: Where does `write-manifest` write? → A: Under `--out DIR` (`DIR/dev/*` and `DIR/manifest.json`), never into the
  repository; the author copies the files. This keeps the command a read of the tree and makes equivalence a byte
  compare with the committed folder.
- Q: The version 1 manifest's `generator` block names validity.py and its sha256 at authoring time (informational). What
  does the C++ `write-manifest` put there? → A: It carries `definitions`, `generator` and `test.regenerate` over from
  the existing manifest unchanged (validity.py carries `definitions` the same way), so an unchanged generator output
  reproduces the committed manifest byte for byte; the fixtures stay pinned by their own hashes.
- Q: Is the self-test (planted defects) part of `check` and `check-definitions`? → A: Yes, behind `--self-test`, with
  the same planted cases and expected reasons as validity.py.
- Q: Does `check` regenerate the test split every time? → A: Yes by default (as validity.py); `--no-regenerate` limits it
  to the committed files (the self-test uses that mode, as validity.py does).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Check the committed fixtures (Priority: P1)

`studio theory fixtures check --root REPO` reports every problem validity.py `theory check` reports, with the same
text, and passes on the committed tree.

**Independent Test**: run `check` on the committed tree (pass) and on a copy with one planted byte change in a dev
`.mid` file (fail with `fixture file changed: dev/<name>`).

**Acceptance Scenarios**:

1. **Given** the committed tree, **When** `check` runs, **Then** exit 0, outcome `pass`, problems empty.
2. **Given** a copy of tests/r6/theory/fixtures with one byte flipped in a dev file, **When** `check --root COPY
   --no-regenerate` runs, **Then** exit 0 (the studio convention: verdicts of checks that ran are reported in the outcome), outcome `fail`, and the problems include `fixture file changed: dev/<name>`.
3. **Given** `--self-test`, **When** `check` runs, **Then** the seven planted defects of validity.py's self test
   (moved label, rule without hard negatives, changed fixture byte, unlisted file, key label in a wrong key,
   unplanted instance, definitions changed) are each reported with their reason, and the run passes.

### User Story 2 - Check the frozen definitions (Priority: P1)

`studio theory fixtures check-definitions --root REPO [--self-test]` reports the definitions problems validity.py
reports (sha differs from the manifest, rule section missing, rule without a cited source or worked example, key worked
example values), with the same text.

**Acceptance Scenarios**:

1. **Given** the committed definitions, **When** the command runs, **Then** exit 0 and the result names the sha256.
2. **Given** `--self-test`, **When** it runs, **Then** the three planted cases (one changed byte, removed source,
   removed worked example) are each reported with their reason.

### User Story 3 - Write the version 1 manifest (Priority: P2)

`studio theory fixtures write-manifest --root REPO --out DIR` regenerates both splits, refuses when any label or
count problem exists (exit 5 `studio.validation.fixtures`, the first 50 problems in the message), and otherwise writes `DIR/dev/*` and `DIR/manifest.json`, which equal
the committed files byte for byte.

**Acceptance Scenarios**:

1. **Given** the committed tree, **When** the command runs, **Then** exit 0 and `DIR/manifest.json` and every
   `DIR/dev/*` file equal tests/r6/theory/fixtures.
2. **Given** definitions whose sha256 differs from the manifest, **When** the command runs, **Then** exit 5 `studio.validation.fixtures` with
   `the definitions changed after the freeze; refusing to write the manifest`, nothing written.

### Edge Cases

- A label without its note list, or one claiming an existing piece, is a problem with validity.py's text.
- More than 200 problems: all are in the result (validity.py prints only the first 200; the count is the same).
- The output folder rules (missing, non-empty without `--overwrite`, dry run) are MG-924's.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `check` MUST compute the problems of validity.py `check` (definitions sha, unlisted/missing/changed files,
  dev set hash, label problems, count problems, and with regeneration: dev differences, test groups, test set hash,
  test label and count problems) with identical problem strings, in the same order.
- **FR-002**: `check --self-test` MUST plant validity.py's seven defects in memory copies and add
  `self-test <name>: expected '<needle>', got [...]` for any not reported; the planted cases never touch the tree.
- **FR-003**: `check-definitions` MUST compute validity.py `definitions_problems` (frozen sha, sections of the nine
  rules and key.estimate, cited source, worked example, the key worked example recomputed with the frozen Pearson
  procedure and profiles of section 12 and its ten printed values); `--self-test` adds the three planted cases.
- **FR-004**: `write-manifest` MUST refuse (exit 5 `studio.validation.fixtures`) when the definitions sha differs from the existing manifest or any
  label or count problem exists, and otherwise write the dev files and the manifest (`mg.theory.fixture_manifest/1`,
  `indent=1`) under `DIR`, carrying `definitions`, `generator` and `test.regenerate` from the existing manifest.
- **FR-005**: Results MUST use schema `mg.studio.theory_fixtures_check/1` with `action`, `outcome` (`pass` | `fail` |
  `written`), `problems` (list of strings), `problem_count`, `definitions_sha256`; `check` adds `regenerated` and `self_test`;
  `write-manifest` adds `files` and `output`. No clock, host or absolute path; repository-relative names only.
- **FR-006**: Exit codes: 0 when the check ran (outcome `pass` or `fail`) or the manifest was written; 5
  `studio.validation.fixtures` when write-manifest refuses; 2 `studio.usage.params`; 3 `studio.io.inputs` (an input under `--root` missing); 3 `studio.io.output`
  and 7 `studio.output.exists` for write-manifest's output folder.
- **FR-007**: The check code MUST be Qt-free mg_core (same module), must not include or link the product theory checker,
  key estimator, or cadence and voice-leading code (it uses the frozen detector and Pearson procedure of validity.py),
  and is listed in `governance.r7_generator_independence` when that test is on main (else a marked open task).
- **FR-008**: The commands MUST be registered for both hosts with the mg.studio.cli/1 envelope, exit-code table,
  closed parameter schema, catalog docs and generated client wrappers.
- **FR-009**: Tests MUST use only the committed tree, memory or temporary copies with planted changes; never registered
  evaluation inputs or out/r6-holdout.
- **FR-010**: The equivalence evidence (pass on the committed tree, the planted byte reason, the self tests, the
  write-manifest byte compare) MUST be recorded in `specs/926-mg-926-studio-theory-fixtures-check/equivalence-log.md`.

### Key Entities

- **Problem**: one validity.py problem string.
- **Manifest v1**: `mg.theory.fixture_manifest/1` (counts, definitions, dev files and set hash, generator, seed family
  and offsets, test groups, set hash, regenerate).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: `check` passes on the committed tree and reports `fixture file changed: dev/<name>` for the planted byte.
- **SC-002**: Every self-test case of both commands is reported with its validity.py reason.
- **SC-003**: `write-manifest` output equals the committed manifest and 1,605 dev files byte for byte.
- **SC-005**: `check` with regeneration of both splits finishes in under 10 minutes on the development machine.
- **SC-004**: `ctest -R "^(core\.r7_theory_fixtures_check|cli\.r7_theory_fixtures)$"` passes.

## Assumptions

- validity.py stays until MG-963..965; its CTests remain the reference meanwhile.
- A failed check exits 0 with outcome `fail`: the studio exit table (src/cli/studio_core.h) reports verdicts of checks
  that ran in the outcome; scripts and CTests test the outcome.
