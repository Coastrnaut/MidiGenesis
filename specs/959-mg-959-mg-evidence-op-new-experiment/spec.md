# Feature Specification: `mg_evidence op new-experiment/freeze` (MG-959)

**Feature Branch**: `feat/mg-956-959-orchestration-3`

**Created**: 2026-12-08

**Status**: Draft

**Input**: Round 7 plan entry MG-959 (docs/lab/engineering/rounds/round7/round7-plan.md, group OC): port `op
new-experiment` (the MG-752 scaffold) and `op freeze` to the evidence tool's operator; the r6-new-experiment skill calls
the executable. Lead decision 2026-12-07 (cycle-time rule 7, section 11.1): the reproducibility lint scanner (tokenizer,
shape helpers, the five rules and the repository domain) is split off as plan sub-id MG-959b; MG-959 keeps the scaffold, freeze and skill
stories below and the seam freeze calls (the pre-spec numbering "1, 2 and 4" of section 11.1 refers to no committed folder). Acceptance is research's docs/lab/paper/v2/equivalence-checklist.md
section 5: rows O1 (freeze write) and O5 (reproducibility lint, completed with MG-959b), inputs 5.1, rule 5.3.

## Clarifications

### Session 2026-12-08

- Q: Which planted problems stand for row O1's "changed byte, underpowered entry, bad claim family, add-only new entry" in `op freeze`? → A: `op freeze` has its own integrity checks: a changed fixture byte (`op.freeze.fixture_hash`), an empty field (`op.freeze.field_missing`), a paid cost class (`op.freeze.cost_not_offline`), a second freeze (`op.freeze.frozen`) and add-only experiment folders. The registration freeze cases (underpowered entry, bad claim family in the experiments file) belong to `mg_evidence freeze write` (MG-914) and stay covered by governance.r7_freeze_parity; MG-959 does not duplicate them.
- Q: What does the lock's `lint` field hold before MG-959b lands? → A: An empty list from the lint seam; MG-959's tests use only lint-free drafts (the scaffold's run.py has no finding under studio.py's lint), and the lead records MG-959 only on a gate that also holds MG-959b, so no recorded build carries the seam alone.
- Q: Where does `op freeze` find the experiments when `--root` is not given? → A: In the repository found from the evidence tool's folder (as MG-956), the same default as studio.py's REPO.
- Q: How does the r6-new-experiment skill call the executable when the build folder varies? → A: The skill names `mg_evidence op new-experiment <name>` and `mg_evidence op freeze <name>` from the Release build folder (build/windows-msvc/Release/mg_evidence.exe, as CLAUDE.md names mg_ledger), with studio.py named as the equivalent oracle until MG-963b.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Scaffold a new offline experiment (Priority: P1)

A researcher (through the r6-new-experiment skill) creates a new experiment with `mg_evidence op new-experiment NAME
[--root DIR]`. The tool writes docs/lab/experiments/NAME/ with the draft preregistration (the 23 fields), the run.py
template, an empty fixtures.json and a results/ folder, exactly as studio.py does, and refuses a bad or existing name.

**Why this priority**: the scaffold is the start of every new experiment; its files are hashed into the lock, so a
different byte changes the lock.

**Independent Test**: on a synthetic root, the same name is scaffolded by studio.py and by the evidence tool into two
roots; every file is byte-identical and the printed documents are equal.

**Acceptance Scenarios**:

1. **Given** an empty synthetic root, **When** `op new-experiment demo` runs through both tools, **Then** prereg.md,
   run.py and fixtures.json are byte-identical and both print name, folder, files and the field count 23.
2. **Given** an existing experiment or a name outside `[a-z0-9][a-z0-9-]{0,63}`, **When** it is scaffolded, **Then**
   both tools exit 7 with `op.scaffold.name` and write nothing.

---

### User Story 2 - Freeze a filled preregistration (Priority: P1)

The researcher freezes the experiment with `mg_evidence op freeze NAME [--root DIR]`. The tool refuses (exit 7) an
experiment that is already frozen, an empty or missing field, a cost class other than offline, and a fixture whose
sha256 differs or whose file is missing; otherwise it writes prereg.lock.json (schema mg.r6.experiment.lock/1: the
sha256 of prereg.md, run.py and fixtures.json, and the lint findings) and prints the lock.

**Why this priority**: the lock is the integrity pin the runner checks before it runs an experiment (`run --entry`).

**Independent Test**: planted defects (an empty field, a paid cost class, a changed fixture byte, a missing
experiment, a second freeze) give the same exit, code and message through both tools and write no lock; a valid draft
gives a byte-identical lock.

**Acceptance Scenarios**:

1. **Given** a planted defect, **When** it is frozen by both tools, **Then** both give the same exit (7, or 3 for a
   missing experiment), code and message, and no lock exists.
2. **Given** a valid filled draft with one listed fixture, **When** it is frozen by both tools, **Then** the locks are
   byte-identical.
3. **Given** a frozen experiment and a second new one, **When** the second is scaffolded and frozen, **Then** the first
   experiment's files and lock are unchanged (add-only) in both tools, and a second freeze of the first is refused
   with `op.freeze.frozen`.

---

### User Story 3 - The skill calls the executable (Priority: P2)

The r6-new-experiment skill tells the agent to call `mg_evidence op new-experiment` and `mg_evidence op freeze`
instead of the Python wrapper, with the same arguments and outputs.

**Why this priority**: row O9 for these two verbs; the Python wrapper becomes thin in MG-963b.

**Independent Test**: the skill text names the executable commands, and the skills checks still pass.

**Acceptance Scenarios**:

1. **Given** the r6-new-experiment skill, **When** it is read, **Then** its scaffold and freeze steps call `mg_evidence
   op new-experiment` and `mg_evidence op freeze`.

### Edge Cases

- `op new-experiment` or `op freeze` with no name, two names, or an unknown option: exit 7 `op.scaffold.name` (no name)
  or exit 2 (unknown option), as studio.py.
- A fixture list entry whose path is missing: refused as a changed fixture.
- The lint (MG-959b) never refuses: it only records findings in the lock.
- A secret-like argument: refused with exit 5 before anything is written (MG-956).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `op new-experiment NAME [--root DIR]` MUST write prereg.md (title, instructions, the 23 fields of
  studio.py PREREG_FIELDS), run.py (studio.py RUN_TEMPLATE with the name), fixtures.json and results/, byte for byte as
  studio.py, including the platform line end of these text-mode files (CRLF for each line end on Windows), and print
  {name, folder (relative to the root, forward slashes), files, fields}.
- **FR-002**: The name rule and refusals MUST equal studio.py (`op.scaffold.name`, exit 7).
- **FR-003**: `op freeze NAME [--root DIR]` MUST apply studio.py's checks in its order (no prereg.md: io exit 3
  `op.io.no_experiment`; a lock exists: `op.freeze.frozen`; a field empty or missing: `op.freeze.field_missing`, first in
  PREREG_FIELDS order; Cost class not `offline`: `op.freeze.cost_not_offline`; a listed fixture, a path relative to the
  root, whose file is missing or whose sha256 differs: `op.freeze.fixture_hash`, first in list order), each with
  studio.py's message, and write prereg.lock.json (indented by 2, sorted keys, final newline, platform line ends) only
  when all pass. A field is read from a line `- **Field**: value` (value trimmed; the last such line wins; empty is
  missing). A fixture entry without `path` is an internal error (exit 1 `op.internal`), as studio.py.
- **FR-004**: The lock's `lint` field MUST come from the reproducibility lint seam; MG-959 ships the seam, MG-959b
  fills it with the scanner. MG-959 is recorded only on a gate that holds both parts (lead decision).
- **FR-005**: The r6-new-experiment skill MUST call the executable for these verbs.
- **FR-006**: Equivalence MUST be shown only on allowed inputs (checklist 5.1): synthetic roots and planted copies;
  never the registered entries, frozen.json, the holdout, its backup or the sealed briefs. The comparison MUST be
  mechanical (byte compare of every written file and the printed documents); no field is declared as code identity.
- **FR-007**: The verdict test MUST print its OK line only on a passing outcome and include a planted failing case.
- **FR-008**: The tool MUST never write the experiment registration (frozen.json, multiplicity_registry.json, the
  experiments file): op freeze writes only the experiment's own prereg.lock.json.

### Key Entities

- **Experiment folder**: docs/lab/experiments/NAME/ with prereg.md, run.py, fixtures.json, results/, prereg.lock.json.
- **Lock**: schema, name, prereg_sha256, run_sha256, fixtures_sha256, lint [{rule, file, line}].

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 3 of 3 scaffold files are byte-identical between the tools.
- **SC-002**: 100% of the planted freeze defects give the same exit, code and message, and none writes a lock.
- **SC-003**: The lock of a valid lint-free draft is byte-identical between the tools.
- **SC-004**: `ctest -R "^(evidence\.r7_op_new_experiment)$"` passes.

## Assumptions

- Row O1's freeze.py cases (changed entry byte, underpowered entry, bad claim family, add-only new entry) belong to the
  registration freeze `mg_evidence freeze write` (MG-914, governance.r7_freeze_parity); `op freeze` maps them to its own
  integrity checks (changed fixture byte, missing field, cost class, add-only experiment folders).
- Until MG-959b lands, the lint seam returns no findings; MG-959's tests use lint-free drafts only.
- Depends on MG-956 (the op dispatcher) and MG-914.
