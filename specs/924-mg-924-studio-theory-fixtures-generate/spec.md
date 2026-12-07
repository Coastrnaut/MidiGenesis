# Feature Specification: studio theory fixtures generate (MG-725 version 1 passages from C++)

**Feature Branch**: `feat/mg-924-926-theory-fixtures` (group G5a, Round 7)

**Created**: 2026-12-07

**Status**: Draft

**Input**: User description: "MG-924 — `studio theory fixtures generate --split dev|test --out DIR`: port the validity.py MG-725 version 1
theory fixture generator (plants, passages, grid voicing search, key passages and contradictions, worked examples,
exhaustive detector of the frozen definitions, SMF and MGL writers) to Qt-free C++ in src/theory. Regeneration is
byte-identical to the committed dev fixtures and to the committed manifest's test group hashes and set hashes for both
splits (a different byte is a defect, not a new version). The generator uses only the frozen theory definitions and
its own SMF/MGL writers, never the product theory checker, key estimator or cadence and voice-leading code (research
I1; checked by governance.r7_generator_independence from G5b). Registered in the studio catalog for both hosts;
canonical JSON; no clock, host or absolute path outside an environment block; seeded draws only."

Authority: docs/lab/engineering/rounds/round7/round7-plan.md section "G5a — Theory fixtures" (MG-924) and its common
conditions (a), (b), (e), (f) I1; research's equivalence checklist (docs/lab/paper/v2/equivalence-checklist.md).

## Clarifications

### Session 2026-12-07

Resolved by the group agent with documented, reversible defaults (autonomous run rule):

- Q: Where does the generator get the definitions sha256 that every label carries? → A: From the definitions file
  named by `--definitions FILE` (its sha256, as validity.py reads it); without `--definitions` the frozen version 1
  sha256 (c89e75d8...a9a8, the manifest's `definitions.sha256`) is used, so the command does not depend on the working
  directory; a missing file is exit 3 (`studio.io.definitions`). The result reports the sha256, never the path.
- Q: What does `--overwrite` do to files already in `DIR/<split>/`? → A: Same-named files are replaced and other files
  are left alone (validity.py writes over without deleting); without `--overwrite` a non-empty `DIR/<split>/` is
  refused with exit 7.
- Q: Does the result list every file? → A: No: groups (files and sha256 per group), the set hash and the file count;
  the files themselves are on disk.
- Q: May the generator run items in parallel? → A: Yes, at most 4 worker threads (repository helper limit), each item
  with its own seeded stream, assembled in plan order, so the bytes do not depend on the thread count (as validity.py
  with its 4 processes).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Regenerate the development split from the studio (Priority: P1)

An experiment script or an engineer runs `studio theory fixtures generate --split dev --out DIR` and gets the 1,605
files of the MG-725 version 1 development split (passage note lists, labels, SMF files and MGL plans) under
`DIR/dev/`, each byte-identical to the committed file under tests/r6/theory/fixtures/dev/.

**Why this priority**: the development split is committed; byte-identity with it is the direct proof that the C++ port
computes the same thing as validity.py (research question R3: a different byte is a defect).

**Independent Test**: generate the dev split into a temporary folder and compare every file's bytes with the
committed folder and every sha256 with the committed manifest's `dev.files`; compare the dev set hash with
`dev.set_sha256`.

**Acceptance Scenarios**:

1. **Given** the committed manifest and dev folder, **When** `generate --split dev --out DIR` runs, **Then** exit is 0,
   `DIR/dev/` holds exactly the committed file names, every file is byte-identical, and the result's `set_sha256`
   equals the manifest's `dev.set_sha256`.
2. **Given** two runs of the same command on the same binary, **When** their result envelopes are compared, **Then**
   the bytes are equal (no clock, host or absolute path in the result).

---

### User Story 2 - Regenerate the uncommitted test split (Priority: P1)

The test split (9,216 passages) is not committed; the manifest pins it by per-group hashes and a set hash. Running
`generate --split test --out DIR` reproduces it so that every group's file count and sha256 and the set hash equal the
committed manifest's `test.groups` and `test.set_sha256`.

**Why this priority**: the test split is the evaluation set of the theory checkers; the C++ generator replaces the
Python regeneration route named in the manifest's `test.regenerate`.

**Independent Test**: generate into a temporary folder and compare the result's `groups` and `set_sha256` with the
manifest; no file of the test split is committed or read from a registered location.

**Acceptance Scenarios**:

1. **Given** the committed manifest, **When** `generate --split test --out DIR` runs, **Then** each of the 40 groups'
   `files` and `sha256` and the set hash equal the manifest.
2. **Given** a planted change (one generated byte flipped in a copy of the output), **When** the group hash is
   recomputed by the test, **Then** it differs from the manifest (the comparison is not vacuous).

---

### User Story 3 - Generator independence from the product checkers (Priority: P2)

A reviewer can see that labels come from construction and from the frozen definitions only: the generator's sources
include and link nothing of the product theory checker, the key estimator, or the cadence and voice-leading code.

**Why this priority**: research review I1; without it the fixtures could share a defect with the code they evaluate.

**Independent Test**: CTest `governance.r7_generator_independence` (owned by group G5b) lists the generator sources and
fails on a planted dependency.

**Acceptance Scenarios**:

1. **Given** the generator sources are in the independence list, **When** the governance test runs, **Then** it passes;
   **When** a planted include of a product checker header is added to a copy, **Then** it fails.

---

### User Story 4 - Studio catalog command (Priority: P2)

The command is listed in `studio --help --json` for both hosts (midigenesis_ws and midigenesis_studio_core) with the
mg.studio.cli/1 envelope, its exit codes, a closed parameter schema, catalog docs and a generated Python client wrapper
(`api.theory_fixtures_generate`).

**Independent Test**: the catalog completeness, catalog docs and client-wrapper governance tests pass; a CLI test runs
the command through the host with `--json` and checks the envelope and usage errors.

**Acceptance Scenarios**:

1. **Given** no `--split`, **When** the command runs, **Then** exit 2 with `studio.usage.params` and nothing is written.
2. **Given** `--out` names a missing folder, **When** the command runs, **Then** exit 3 (`studio.io.output`).
3. **Given** `DIR/<split>/` already holds files and `--overwrite` is not given, **When** the command runs, **Then** exit 7
   (`studio.output.exists`) and nothing is changed.
4. **Given** `--dry-run`, **When** the command runs, **Then** the result is computed and reported and nothing is written.

### Edge Cases

- A draw that the search cannot fill within its budget restarts with the same stream (as validity.py); more than 400
  restarts is an internal error (exit 1), never a silently different passage.
- A draw whose detector findings differ from the construction label is rejected and counted in `rejected_draws`.
- A worked example whose detector findings differ from the text is an internal error (exit 1).
- Output of the test split is large (36,264 files); the command writes only under `DIR/<split>/`.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio theory fixtures generate --split dev|test --out DIR [--overwrite] [--dry-run]` MUST produce the
  MG-725 version 1 split as validity.py `theory generate` does: the same file names and bytes, written under
  `DIR/<split>/`.
- **FR-002**: The dev split MUST be byte-identical to tests/r6/theory/fixtures/dev/ (1,605 files) and match the
  manifest's `dev.files` and `dev.set_sha256`; the test split MUST match `test.groups` (files and sha256 per group) and
  `test.set_sha256`.
- **FR-003**: The port MUST cover every part of the generator: the plan of each split, the rule-passage plants and
  hard negatives, the grid search and voicings, the exhaustive detector of the frozen definitions (sections 2-11), the
  key passages (K1-K6) and contradictions, the worked examples of the definitions (dev only), the labels, the note list
  JSON, the SMF writer and the MGL writer.
- **FR-004**: All draws MUST come from the core's seeded xoshiro256** stream (RandomStream) with the validity.py seeds
  (seed family 20261203, offsets dev 0 and test 500000); no clock, no std:: distribution.
- **FR-005**: The generator MUST NOT include or link the product theory checker, the key estimator or the cadence and
  voice-leading code; its sources are listed in `governance.r7_generator_independence` (G5b).
- **FR-006**: The generator MUST be Qt-free mg_core code (src/theory); the studio handler only parses options, calls it
  and writes files.
- **FR-007**: The result MUST be canonical JSON (sorted keys, LF, shortest round-trip floats) with schema
  `mg.studio.theory_fixtures_generate/1`: split, version (1), definitions_sha256 (the sha256 the labels carry), file
  count, `groups` ({group: {files, sha256}}), `set_sha256` (as the manifest records it: dev paths prefixed `dev/`, test paths bare), and `output`
  ({written, files}); it MUST NOT contain a clock
  value, host name or absolute path.
- **FR-008**: The command MUST be registered for both hosts with the mg.studio.cli/1 envelope, exit codes 0, 1, 2, 3,
  7, a closed parameter schema, examples, the regenerated catalog docs and the generated client wrapper.
- **FR-011**: `--definitions FILE` names the frozen definitions file whose sha256 the labels carry (default: the
  frozen version 1 sha256 recorded in the manifest); missing or unreadable is exit 3 (`studio.io.definitions`).
- **FR-012**: Items MAY be built by at most 4 worker threads; the output MUST be assembled in plan order and be
  byte-identical for any thread count.
- **FR-009**: Usage errors (missing or unknown split, missing --out, unknown option) MUST exit 2 with
  `studio.usage.params` before anything is written; a missing `--out` folder exits 3 (`studio.io.output`); a missing
  definitions file exits 3 (`studio.io.definitions`); an existing non-empty `DIR/<split>/` without `--overwrite` exits 7
  (`studio.output.exists`); a search past its restart limit or a worked example that disagrees with its text exits 1
  (`studio.internal`), with nothing written.
- **FR-013**: The byte-identity comparison (dev files, dev set hash, test groups and set hash, the planted case) MUST be
  recorded in `specs/924-mg-924-studio-theory-fixtures-generate/equivalence-log.md` with the commit it ran on.
- **FR-010**: Tests MUST use only the committed MG-725 fixtures and manifest (dev), regeneration of the test split into
  a temporary folder, synthetic and planted inputs; never registered evaluation inputs or out/r6-holdout.

### Key Entities

- **Split**: dev or test; a fixed ordered plan of items (rule, key, contradiction) plus, for dev, the worked examples.
- **Passage file set**: `<pid>.notes.json`, `<pid>.label.json`, `<pid>.mid` and, when expressible, `<pid>.mgl`.
- **Group**: the files of one plan category (for example `rule/vl.range/neg`, `key/K3/4`); hashed by the set hash
  (sha256 of the sorted lines `<path> <sha256>`).

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 1,605 of 1,605 dev files byte-identical to the committed files; the dev set hash equals the manifest.
- **SC-002**: 40 of 40 test groups and the test set hash equal the manifest.
- **SC-003**: Two runs give byte-identical results; the result contains no absolute path, host name or clock value.
- **SC-004**: `ctest -R "^(core\.r7_theory_fixtures_v1|cli\.r7_theory_fixtures_generate|governance\.r7_generator_independence)$"`
  passes (the governance test once G5b has landed it).
- **SC-005**: The full test split regenerates in under 10 minutes on the development machine (validity.py's route is
  the baseline it replaces).

## Assumptions

- The committed MG-725 dev fixtures and manifest are the reference; validity.py stays in place (removal is MG-963..965).
- The labels carry the sha256 of the definitions file (`--definitions`), which equals the manifest's
  `definitions.sha256` while the frozen file is unchanged. The check of that value against the
  manifest belongs to MG-926.
- The SMF and MGL writers are the fixture generator's own frozen writers (fixed layout, as in validity.py), not the
  product exporter, because the bytes must equal the committed files.
- `governance.r7_generator_independence` is created by G5b (MG-927); this feature adds its sources to that test's list
  when it is on main, otherwise leaves a marked open task for the lead.
