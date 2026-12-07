# Feature Specification: theory fixtures version 2 relabelling in C++ (MG-925)

**Feature Branch**: `feat/mg-924-926-theory-fixtures` (group G5a, Round 7)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-925 — theory fixtures version 2 relabelling in C++: `studio theory fixtures generate
--version 2` ports validity.py build_v2/write-v2 (MG-874 C1-C13 relabel of the committed version 1 dev worked examples,
hard negatives and cd.pac_appoggiatura passages, the we-10c C3 bass correction, amendments A1 (MG-882) and A2 (MG-887)
label fixes, the 17 new passages V4-V12, and the version 2 manifest) so the whole version 2 set regenerates
byte-identical."

Authority: docs/lab/engineering/rounds/round7/round7-plan.md, G5a, MG-925 (predecessor MG-924) and the plan's common
conditions (a), (b), (e).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Regenerate the version 2 set (Priority: P1)

An engineer runs `studio theory fixtures generate --version 2 --split dev --root REPO --out DIR` and gets the version
2 fixture set (316 files under `dev/` plus `manifest.json`) under `DIR/fixtures-v2/`, each byte-identical to
tests/r6/theory/fixtures-v2.

**Why this priority**: the version 2 set is what the MG-874/882/887 checkers are scored on; the C++ route must equal
the committed bytes before validity.py's write-v2 can be retired.

**Independent Test**: generate into a temporary folder and compare every file with the committed folder, and the
result's set hash with the committed manifest's `set_sha256`.

**Acceptance Scenarios**:

1. **Given** the committed version 1 dev fixtures, version 2 definitions and amendments A1 and A2, **When** the command
   runs, **Then** exit 0 and all 317 files (manifest included) are byte-identical to tests/r6/theory/fixtures-v2.
2. **Given** a copy of the inputs with one planted byte changed in a version 1 label that version 2 relabels, **When**
   the set is built from the copy, **Then** at least one output byte differs from the committed set (the comparison is
   live).
3. **Given** a root without the version 2 definitions or an amendment file, **When** the command runs, **Then** exit 3
   (`studio.io.inputs`) naming the missing input by its repository-relative path, nothing written.

### User Story 2 - One command row, two versions (Priority: P2)

`--version 1` (default) keeps MG-924's behaviour unchanged; `--version 2` with `--split test` is refused (version 2
has only the development set).

**Acceptance Scenarios**:

1. **Given** `--version 2 --split test`, **When** the command runs, **Then** exit 2 `studio.usage.params`.
2. **Given** `--version 1` or no `--version`, **When** the command runs, **Then** the MG-924 result is unchanged.

### Edge Cases

- The relabel reads committed version 1 files only (never regenerates them); a version 1 label missing its note list
  is exit 3.
- Python dict order does not reach the bytes (all JSON is written with sorted keys); list order (expected findings
  appended by A1, expected_absent order) is preserved as validity.py builds it.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `generate --version 2 --split dev --root REPO --out DIR` MUST produce the files validity.py
  `build_v2()` produces, written under `DIR/fixtures-v2/` with the same relative paths (`dev/<file>`, `manifest.json`).
- **FR-002**: Every produced file MUST be byte-identical to tests/r6/theory/fixtures-v2 (316 dev files and the
  manifest); the result's `set_sha256` MUST equal the manifest's `set_sha256`.
- **FR-003**: The port MUST cover: the selection of relabelled version 1 labels (worked examples, hard negatives,
  cd.pac_appoggiatura), change ids C1-C4, the we-10c C3 bass correction of its note list, `expected_absent` and
  `rules_not_applicable` rules, amendment A1 findings (LABEL_FIXES_A1) and A2 (LABEL_FIXES_A2), the 17 new passages
  (NEW_PASSAGES) and the version 2 manifest (definitions, amendments, base manifest sha256, generator, files, set hash,
  counts).
- **FR-004**: Inputs MUST be read from REPO by their fixed repository-relative paths: tests/r6/theory/fixtures/dev,
  the version 2 definitions and the two amendment files; the result names no path.
- **FR-005**: The relabel code MUST NOT include or link the product theory checker, key estimator or cadence and
  voice-leading code (same independence rule and test as MG-924).
- **FR-006**: The result MUST use schema `mg.studio.theory_fixtures_generate/1` with `version` 2, `split` dev,
  `definitions_sha256` (the version 2 sha256), `files`, `groups` (one group `v2` with files and set hash), `set_sha256`
  (the manifest's form: dev files only), `manifest_sha256`, `output` and `outcome` `generated`; no clock, host or
  absolute path.
- **FR-007**: `--version` MUST accept 1 and 2 only (else exit 2); `--version 2` with `--split test` MUST exit 2
  `studio.usage.params`; a missing input under REPO MUST exit 3 `studio.io.inputs`; output refusals as MG-924.
- **FR-008**: Tests MUST use only committed fixtures and planted copies of them in a temporary folder.

### Key Entities

- **Version 2 set**: relabelled version 1 labels (`mg.theory.fixture_label/2`) with their (possibly corrected) note
  lists, new passages, and `manifest.json` (`mg.theory.fixture_manifest/2`).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 317 of 317 files (316 dev files and the manifest) byte-identical to tests/r6/theory/fixtures-v2.
- **SC-002**: The planted change yields at least one differing output file.
- **SC-003**: `ctest -R "^(core\.r7_theory_fixtures_v2|cli\.r7_theory_fixtures_generate)$"` passes.
- **SC-004**: Two runs give byte-identical results.

## Assumptions

- `--root` defaults to the working directory; tests pass the source tree explicitly.
- The committed version 1 manifest sha256 and definitions sha256 recorded by version 2 are the frozen constants of
  validity.py (V1_MANIFEST_SHA, V1_DEFINITIONS_SHA); MG-926's checks compare them with the files.
- Output folder `fixtures-v2` mirrors the committed folder name so a recursive diff is direct.
