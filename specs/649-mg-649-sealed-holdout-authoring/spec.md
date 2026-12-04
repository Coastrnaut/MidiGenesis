# Feature Specification: Sealed holdout authoring

**Feature Branch**: `feat/mg-649-sealed-holdout`

**Created**: 2026-12-04

**Status**: Draft

**Input**: User description: "MG-649 (R6-245) Sealed holdout authoring. Why: theme T31 (Recorded LLM plans); enables the experiments of theme T31. Who: the engineering lead, feature agents and the research lead. Behaviour: the round has one set of LLM-written units that no instrument or entry was tuned on (M9), and its authoring is a feature with an owner, not a lead step."

## Clarifications

### Session 2026-12-04

- Q: Who writes the set? → A: A fresh feature agent with no instrument access; the lead only spawns it with the preamble, this section and the MGL documentation.
- Q: Where are the files? → A: In {main}/out/r6-holdout/ of the main checkout (preamble P1); only their hashes and the brief-target schema are committed.
- Q: Why before batch 5? → A: So the set exists, sealed, before the runner and the instruments are written.
- Q: Does this feature contact a provider or change offline behaviour? → A: No. Offline only, zero outbound connections, 0 USD.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A sealed, verifiable holdout set exists before the instruments (Priority: P1)

The research lead and the engineering lead need one set of LLM-written units (30 prose briefs, 30 target sidecars, 12 MGL songs) that no Round 6 instrument, runner or preregistered entry was tuned on. The set is written once by this feature, kept outside the repository, and only its hashes are committed, so anyone can later prove that the files used at unseal are exactly the files written now.

**Why this priority**: Without the sealed set the held-out experiments of theme T31 have no untouched data; everything else in this feature supports this.

**Independent Test**: Run the governance test `governance.r6_holdout_sealed`; it parses the committed hash file, checks the counts and the format and recomputes the set hash.

**Acceptance Scenarios**:

1. **Given** the committed hash file `tests/fixtures/r6/holdout/sealed.sha256`, **When** the governance test reads it, **Then** it lists exactly 72 file hashes (30 briefs, 30 sidecars, 12 MGL songs), one per line as `<sha256>  <relative path>` sorted by path, followed by exactly one `set <sha256>` line.
2. **Given** the hash file, **When** the set hash is recomputed as the sha256 of the 72 file lines joined with LF, **Then** it equals the recorded `set` value.
3. **Given** a hash file with a changed file line, a missing line, a wrong count, unsorted paths or a wrong set hash, **When** the check runs on it, **Then** the check fails and names the defect (negative case).
4. **Given** the shared holdout directory of the main checkout holds the 72 files, **When** each file is hashed, **Then** every hash equals its line in the hash file (checked at authoring time and recorded in the evidence; the governance test skips this comparison when the directory is absent, as in CI).

---

### User Story 2 - No holdout file ever enters the repository (Priority: P1)

Feature agents and the lead need assurance that the sealed units cannot be seen by instrument authors before unseal: no file whose sha256 is listed may be tracked in the repository.

**Why this priority**: A committed holdout file breaks the seal and makes the set unusable for the held-out experiments.

**Independent Test**: The governance test hashes every file tracked by git and compares against the 72 listed hashes.

**Acceptance Scenarios**:

1. **Given** the repository at the feature commit, **When** every repository file in scope of FR-003 is hashed, **Then** none of the hashes equals a listed holdout file hash and no path other than `sealed.sha256` exists under `tests/fixtures/r6/holdout/`.
2. **Given** a planted tracked file whose content equals a listed holdout file, **When** the check runs, **Then** it fails and names the file (negative case).

---

### User Story 3 - The brief-target schema is committed and the sidecars follow it (Priority: P2)

Later features (the frozen fixture set R6-004 and the unseal R6-235) need one committed schema for checkable brief targets (tempo, metre, key, length in bars and an ordered section list) so that sidecars written here and elsewhere are comparable; every target field states whether the brief prose states it.

**Why this priority**: The schema is shared with R6-004; the sealed sidecars are useless without it.

**Independent Test**: The governance test parses the schema as JSON and checks its required fields.

**Acceptance Scenarios**:

1. **Given** `tests/fixtures/r6/brief-targets.schema.json`, **When** it is parsed, **Then** it is valid JSON, declares a JSON Schema draft, and requires tempo_bpm, metre, key, length_bars and sections, each target carrying a boolean `stated_in_text`.
2. **Given** a malformed or incomplete schema (a required target or `stated_in_text` missing), **When** the check runs on it, **Then** it fails (negative case).
3. **Given** the 30 sidecars at authoring time, **When** each is checked against the schema, **Then** all 30 are valid (recorded in the authoring evidence).

---

### User Story 4 - The authoring is owned and auditable (Priority: P2)

The engineering lead needs an authoring record naming the model id, the date and every file the authoring agent read, so it can be verified that no instrument file was read, and the feature must sit in a batch before batch 5 so the seal predates the runner, the instruments and the evidence build freeze.

**Why this priority**: The seal's value depends on provable independence from the instruments.

**Independent Test**: The governance test reads the authoring record and the Round 6 id map.

**Acceptance Scenarios**:

1. **Given** `.autonomy/evidence/MG-649/holdout-authoring.json`, **When** the check reads it, **Then** it names a model id, an ISO date and a non-empty list of files read, and none of the listed files is an instrument path (definition in FR-007).
2. **Given** an authoring record that lists an instrument path, or lacks the model id, date or file list, **When** the check runs on it, **Then** it fails (negative case).
3. **Given** the Round 6 id map, **When** the check looks up R6-245, **Then** its batch number is lower than 5; a batch of 5 or higher fails (negative case).
4. **Given** the hash file is missing, **When** the check runs, **Then** it fails (negative case).

### Edge Cases

- The shared holdout directory is absent (CI, a fresh clone): the repository-side checks still run; only the file-against-hash comparison is skipped and the skip is printed.
- A path in the hash file uses a backslash or an absolute path: rejected; paths are relative with forward slashes.
- Duplicate paths or duplicate hashes in the hash file: rejected.
- Trailing whitespace or a missing final newline in the hash file: the format is exact; extra blank lines are rejected.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The feature MUST produce 30 prose briefs, 30 JSON target sidecars (one per brief) and 12 independent MGL songs, written for the project (no copied music, no artist imitation), and store them only in the main checkout's gitignored shared directory `out/r6-holdout/`.
- **FR-002**: The feature MUST commit `tests/fixtures/r6/holdout/sealed.sha256` with one line per holdout file `<sha256>  <relative path>` (lowercase hex, two spaces, path relative to `out/r6-holdout/`, forward slashes) sorted by path, followed by one line `set <sha256>` where the set hash is the sha256 of the 72 preceding lines joined with LF (no trailing LF in the hashed text); the file ends with one LF.
- **FR-003**: No file whose sha256 is listed in the hash file MAY be in the repository under any name: every tracked or untracked non-ignored repository file is compared under any name (index entries by content identity, untracked or modified files up to 1 MiB by content hash; all holdout files are far smaller), and no path under `tests/fixtures/r6/holdout/` other than `sealed.sha256` may exist before the unseal by R6-235.
- **FR-004**: The feature MUST commit the brief-target schema `tests/fixtures/r6/brief-targets.schema.json` (JSON Schema) with checkable targets tempo_bpm, metre, key, length_bars and an ordered sections list, each target carrying `stated_in_text` (true or false); every sidecar MUST validate against it.
- **FR-005**: The feature MUST write the authoring record `.autonomy/evidence/MG-649/holdout-authoring.json` with the authoring model id, the date, every file read during authoring, the provenance note (written for the project by the feature agent, no copied music) and the per-file hash verification result.
- **FR-006**: The governance test `governance.r6_holdout_sealed` (run with `python -I`) MUST check FR-002 to FR-005 and the batch rule (FR-008), and MUST fail on each negative case of the user stories. Checks that need the holdout files (per-file hashes, sidecar validity) run when the shared holdout directory exists; otherwise the check relies on the authoring record's verification block and prints the skip.
- **FR-007**: An instrument path is any path under `scripts/r6/`, `src/analysis/`, `src/evolution/`, `tests/fixtures/r6/` other than this feature's own files (`tests/fixtures/r6/holdout/` and `tests/fixtures/r6/brief-targets.schema.json`), the file `docs/lab/round6/experiments-r6.md`, and any metric, adherence or theory code (paths under `src/` containing `metric`, `adherence` or `theory`). Reading `docs/lab/round6/prompts.md` is limited to the preamble and the R6-245 section; the record states this.
- **FR-008**: R6-245 MUST be scheduled in a batch numbered lower than 5 in the Round 6 id map, so the hash file exists before the runner, any instrument feature and the evidence build freeze.
- **FR-009**: The feature MUST make zero outbound connections, spend 0 USD and change no product code (no `src/`, no build of any kind); only data, a governance test and its registration are added.

### Key Entities

- **Brief**: a prose description of a piece to be made (genre, mood, tempo, metre, key, length, sections) in plain words; some targets are stated in the text, others only in the sidecar.
- **Target sidecar**: a JSON file per brief with the checkable targets and `stated_in_text` flags, valid against the brief-target schema.
- **Holdout song**: an independent MGL song written for the project.
- **Hash file**: the committed list of 72 file hashes and one set hash.
- **Authoring record**: the evidence file naming model id, date and files read.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: The hash file lists exactly 72 file hashes (30 + 30 + 12) and one set hash that recomputes.
- **SC-002**: 0 tracked repository files match a listed hash.
- **SC-003**: The schema parses and 30 of 30 sidecars validate against it.
- **SC-004**: The authoring record lists 0 instrument paths and names a model id and a date.
- **SC-005**: R6-245 sits in a batch lower than 5.
- **SC-006**: `governance.r6_holdout_sealed` passes, and each of its negative cases fails as specified.

## Assumptions

- MGL validity of the 12 songs is not checked here (no native build); R6-235 checks it at unseal.
- The authoring agent is a fresh feature agent spawned by the lead with only the preamble, the R6-245 section and the MGL documentation; it has no instrument access and writes from the MGL documentation (`docs/mgl/README.md`, `docs/mgl/mgl-1.schema.json`, `docs/samples/*.mgl`) only.
- The holdout files are not reproduced in the repository, the evidence or any report; only their hashes are.
- Traceability: Round 6 id map entry R6-245 / MG-649 (batch 2) and the MG-649 entry of the Round 6 engineering plan; `docs/lab/round6/inventory.md` has no R6-245 row (the feature backs no paper reason), so no inventory row is traced.
- Dependencies: R6-001 (id map); consumers R6-004 (lists the hash file and uses the schema) and R6-235 (unseals after R6-230).
