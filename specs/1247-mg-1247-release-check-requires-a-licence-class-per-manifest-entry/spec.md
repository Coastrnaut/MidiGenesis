# Feature Specification: Release check requires a licence class per manifest entry

**Feature Branch**: `feat/mg-1246-1283-portability-export` (group G-G)

**Created**: 2026-12-12

**Status**: Draft

**Input**: MG-1247 (source group PG-23; keys P3-09, CX015-0543, codex-wave-010:247). `mg_evidence release check`
requires a licence class on every release-manifest entry (code/MIT, model output/provider terms, SoundFont
render/SoundFont licence) and the README lists the classes. Nearest: MG-955 (pass); MG-299, MG-353.

## Clarifications

### Session 2026-12-12

Autonomous run (lead standing rule): each question resolved with the recommended default.

- Q: Should the retained Python oracle (`evidence.py release`) also write licence classes? → A: No. evidence.py is the pinned "old side" (MG-915/MG-1083c3); the licence map, the README section and the licence defects are declared C++-only differences, and the equivalence harness (`evidence.r7_release`) strips exactly those before comparing.
- Q: Which assembled release do the planted check cases copy? → A: The `mg_evidence`-assembled release (it carries the map); both tools check the same copy, and the intact copy verifies on both.
- Q: Where are the class names and terms defined? → A: One table in tools/evidence (code_mit: "MIT licence of the MidiGenesis repository (LICENSE)"; model_output: "the model provider's terms of use for generated output"; soundfont_render: "the licence of the SoundFont used for the render"), used by assemble, the README writer and the check.
- Q: How does the check read the README section? → A: It reads the release's README.md and requires one line per class that contains the class name in backticks under the "## Licence classes" heading; a missing README or heading reports `licence_readme` for every class.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Every released file states its licence class (Priority: P1)

A reader of the evidence release (the research lead, a reviewer, the owner before publication) sees for every file in
the release which licence terms govern it: the project's MIT licence, the model provider's terms for model output, or
the SoundFont's licence for audio rendered with it.

**Why this priority**: Publishing model output or SoundFont renders under the MIT label would misstate their terms.

**Independent Test**: Assemble a development release whose outputs include one file of each kind; the manifest gives
each file one class, and `release check` lists the class of every file.

**Acceptance Scenarios**:

1. **Given** a development release with a project table, a model-output file and a SoundFont render, **When**
   `mg_evidence release assemble` writes it, **Then** the manifest's `licences` map gives `code_mit`, `model_output`
   and `soundfont_render` to the three files, one class for every file in `outputs`.
2. **Given** that release, **When** `mg_evidence release check` runs, **Then** its report lists each file with its class
   and the outcome is `verified`.
3. **Given** a manifest without the `licences` map, **When** checked, **Then** every file is reported with defect code
   `licence_missing` and the outcome is `defects`.

---

### User Story 2 - A file without a class is refused, not warned about (Priority: P1)

**Why this priority**: A warning that does not stop verification would let an unclassified file be published.

**Independent Test**: Remove one file's class (or give it an unknown class) in a copy of an assembled release; the check
reports that file with a named code and does not verify.

**Acceptance Scenarios**:

1. **Given** a planted release where one output has no class, **When** checked, **Then** the report has one defect
   `licence_missing` naming that file, and the outcome is `defects` (not `verified`).
2. **Given** a planted release where one output has the class `public_domain` (not a known class), **When** checked,
   **Then** the report has one defect `licence_unknown` naming the file and the class.

---

### User Story 3 - The README explains the classes (Priority: P2)

**Independent Test**: The assembled README has a "Licence classes" section that names every class with its terms; a
planted README missing one class gives defect `licence_readme`.

**Acceptance Scenarios**:

1. **Given** an assembled release, **When** the README is read, **Then** its "Licence classes" section lists
   `code_mit`, `model_output` and `soundfont_render`, each with the terms that govern it.
2. **Given** a planted README with the `soundfont_render` line removed, **When** checked, **Then** the report has defect
   `licence_readme` naming `soundfont_render`.

### Edge Cases

- `README.md` and `release-manifest.json` themselves are not in `outputs` (unchanged) and carry no class.
- A class map entry for a file that is not in `outputs` is reported as `licence_extra` (a stale or invented entry).
- The classification rule at assembly is fixed: audio files (`.wav`, `.flac`, `.ogg`, `.mp3`) are `soundfont_render`;
  files below a `model-outputs/` folder are `model_output`; every other file is `code_mit`.
- Existing check defects (hash, claim status, Holm, pins, reproduce) are unchanged.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `release assemble` MUST write a `licences` map in the release manifest that gives every file of `outputs`
  exactly one class from the fixed set `code_mit`, `model_output`, `soundfont_render`, by the rule in Edge Cases.
- **FR-002**: `release check` MUST list every file of `outputs` with its class in its report (`licences`).
- **FR-003**: `release check` MUST report defect `licence_missing` for a file with no class, `licence_unknown` for a
  class outside the set, `licence_extra` for a class entry without a file, and `licence_readme` for each class the
  README section does not list; any of these makes the outcome `defects`.
- **FR-004**: The assembled README MUST have a "Licence classes" section listing each class with its terms: MIT licence
  of the repository; the model provider's terms of use; the licence of the SoundFont used for the render.
- **FR-005**: The documented differences from the retained Python oracle (`evidence.py release`, which writes no
  licence map) MUST be recorded, and the equivalence test MUST compare everything else unchanged.

### Key Entities

- **Licence class**: one of `code_mit`, `model_output`, `soundfont_render`, with its terms text.
- **Licence map**: manifest field `licences`, file path to class.

## Success Criteria *(mandatory)*

- **SC-001**: In the three-kind development release, 3 of 3 files get the expected class and the check verifies.
- **SC-002**: Each planted case (missing class, unknown class, extra entry, README missing a class, manifest without a
  map) gives exactly its named defect and outcome `defects`.
- **SC-003**: The release equivalence test passes with only the declared licence differences.

## Assumptions

- The release is the Paper v2 evidence release written by `mg_evidence release assemble` (MG-955); "manifest entry" is
  read as each released file (`outputs`), since registered experiment entries are rows, not files.
- Defects are reported with exit 0 and outcome `defects`, as every other release check defect (MG-955 contract); a
  release with any defect is not verified and must not be published.
- The present evidence release holds only project-written files (`code_mit`); the other classes are exercised by the
  development fixture.
