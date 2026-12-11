# Feature Specification: scripts/ without rounds

**Feature Branch**: `specs/r8-1187-1196` (spec folder `specs/1193-mg-1193-scripts-without-rounds`)

**Created**: 2026-12-11

**Status**: Draft

**Input**: MG-1193 (allocated from the engineering allocation draft, section F3 "remove rounds"; batch R1). Owner, PM
session 2026-12-10 18:14/18:15 EST: remove round wording from all live files, frozen kept. Scope as drafted:
"scripts/experiments and other live scripts (60 files); frozen entry scripts pinned by records stay. Research B29:
round strings and names in scripts/experiments; frozen.json and registration entries untouched." Acceptance as
drafted: "must match `governance.no_round_wording` = 0 in its area and `ctest -N` test count old = new; outputs
byte-identical on dev fixtures." Predecessors: MG-1185 (the check and its ratchet) and MG-1083.

Measured on `c034e1d7c` (read-only, plain case-blind word search; the inventory gives exact rows):

- 65 tracked files under `scripts/`: `scripts/README.md`, 21 shared files in `scripts/experiments/` (Python helpers,
  7 JSON data files, `theory_reference/`) and 43 entry folders `e01`..`e65`. No file or folder name carries a round
  word.
- 61 files and about 496 lines carry a round word: 236 plan ids such as `R6-211`, 127 `roundN` (mostly paths such as
  `docs/lab/engineering/rounds/round6/...` and ledger keys), 89 "Round N" history phrases, test names such as
  `r6_stats_parity` and `r7_stats_validate` (renamed by MG-1165), fixture paths `tests/fixtures/r6/...` (renamed by
  MG-1187), the registered path `docs/lab/round6/experiments-r6.md`, and run folders `out/r6-operator` and
  `out/r6-holdout`.
- `scripts/experiments/frozen.json` hashes the experiment entries in `docs/lab/round6/experiments-r6.md` and the
  claim-table rules, not script bytes. `frozen.json` and `multiplicity_registry.json` are registration paths. A sample
  check found no committed record that pins `e01/analysis.py`, `stats.py` or `run_experiment.py` by blob or sha256.
- `scripts/experiments/theory_reference/` is frozen by its own sha256 list, checked by
  `governance.r6_theory_reference_frozen`: pinned.

## Clarifications

### Session 2026-12-11

Autonomous run (lead brief): each answer is a documented reversible default; no blocking questions.

- Q: Which records count when deciding that a script is pinned? → A: Committed files in this repository plus the run
  manifests in the private results checkout (`MidiGenesis-out`) when it is present, read only; holdout folders are
  never read. The search and its hits are written to evidence.
- Q: How is "outputs unchanged" proven for a script with no dev-fixture command? → A: Every changed Python file must
  parse to the same code once docstrings are removed (a comment-only change), and every script with a dev-fixture
  command must also give identical outputs. A file whose parsed code differs is refused.
- Q: Does the allocation's "60 files" limit the area? → A: No; it was an estimate. The area is all 65 tracked files
  measured on `c034e1d7c` (FR-001), `scripts/README.md` included.
- Q: Are help texts printed by `--help` part of the wording change? → A: Yes when only a person reads them; a help
  text that a test matches is kept byte for byte (FR-004).

## User Scenarios & Testing *(mandatory)*

The users are researchers and engineers who read and run the experiment scripts, and the tests and records that
depend on their outputs.

### User Story 1 - Readable scripts with the same outputs (Priority: P1)

A person reads an experiment script and its comments and help text without round history or plan-id noise, and every
script produces byte-identical outputs on the dev fixtures.

**Why this priority**: the experiment Python must stay short and easy to read (CLAUDE.md), and the evidence trail must
not move.

**Independent Test**: run each script's dev-fixture command before and after; outputs equal byte for byte; inventory
live lines in `scripts/` equal the kept lines.

**Acceptance Scenarios**:

1. **Given** every script that a registered test runs on dev fixtures, **When** that test runs before and after the
   change, **Then** every output file and its printed output are byte-identical; every other changed Python file
   parses to the same code once docstrings are removed.
2. **Given** the change, **When** the inventory runs, **Then** the live lines of `scripts/` equal the kept-lines rows
   not marked `other-meaning`.

---

### User Story 2 - Pinned and registered files untouched (Priority: P1)

Scripts pinned by a record, the registration files and the data JSON files keep their bytes.

**Why this priority**: changing a pinned or registered file would break a recorded run or a frozen check.

**Independent Test**: `mg_ledger registration-unchanged --base <before>` passes; the blob hash of every pinned file is
unchanged.

**Acceptance Scenarios**:

1. **Given** `frozen.json`, `multiplicity_registry.json` and every other pinned file, **When** the change lands,
   **Then** their blob hashes are unchanged.
2. **Given** the registration list, **When** it is compared with the base, **Then** it is byte-identical.

### Edge Cases

- A script whose bytes or path are recorded in a committed record or in a run manifest: pinned, left byte for byte,
  listed in kept lines with reason `hash-pinned`.
- A round word inside a string that reaches an output file, a manifest, a hash or a report (for example a plan id
  written into a result): kept (`persisted`), since outputs must stay byte-identical.
- Paths to dated records (`docs/lab/engineering/rounds/...`, `docs/lab/round6/...`): kept (`dated-path`, owner
  MG-1195; the registered path keeps reason `registration`).
- Test names and fixture paths: kept here, owners MG-1165 and MG-1187.
- Run folders under `out/` (`out/r6-operator`, `out/r6-holdout`): kept (`persisted`); the holdout folder is never read
  or listed.
- JSON data files: data, never reworded here.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The area MUST be every tracked file under `scripts/`.
- **FR-002**: A file MUST count as pinned when its path with a hash, its blob hash or its sha256 appears in a
  committed file outside `scripts/`, in `scripts/experiments/frozen.json`, or in a run manifest of the private results
  checkout when present (read only, holdout folders never read; when the checkout is absent, that fact is written to
  `evidence/pins.tsv` and only committed records count); pinned files and the registration files
  MUST keep their bytes.
- **FR-003**: In every other file, comments, docstrings and help text MUST follow MG-1189's comment rules: round
  history dropped, MG ids kept, round-prefixed plan ids dropped beside an MG id, else kept as `plan-id`.
- **FR-004**: Strings that reach an output, a manifest, a hash or a report, and help text a test matches, MUST keep
  their bytes.
- **FR-005**: Every script's outputs on its dev fixtures MUST be byte-identical before and after, and every changed
  Python file MUST parse to the same code once docstrings are removed.
- **FR-006**: The set of registered CTest names MUST be unchanged (sorted test-name lines of `ctest -N`).
- **FR-007**: Kept lines MUST be listed with path, line, reason (`hash-pinned`, `registration`, `persisted`,
  `dated-path`, `test-name`, `fixture-path`, `plan-id`, `other-meaning`) and owner (`MG-1165`, `MG-1187`, `MG-1195` or
  `-`).
- **FR-008**: After the change the live lines of `scripts/` MUST equal the kept-lines rows not marked
  `other-meaning`, and the area's ratchet rows MUST be lowered with `--lower-ratchet`.
- **FR-009**: No file under `out/r6-holdout` or any holdout path MUST be read, listed or run.
- **FR-010**: Evidence MUST be written to the spec folder's `evidence/`: `pins.tsv`, `kept-lines.tsv`,
  `parsed-code.tsv`, `outputs-before.tsv`, `outputs-after.tsv`, and the before and after test-name lists.

### Key Entities

- **Kept line**: path, line, reason, owner.
- **Output capture**: script, dev-fixture command, sha256 of each output file and of the printed output, before and
  after.

## Success Criteria *(mandatory)*

- **SC-001**: 100% of captured outputs are byte-identical (`outputs-before.tsv` equals `outputs-after.tsv`) and 100%
  of `parsed-code.tsv` rows are `yes`.
- **SC-002**: 0 files of `pins.tsv` changed (blob hashes equal) and `mg_ledger registration-unchanged --base <before>`
  passes.
- **SC-003**: Test count and names identical.
- **SC-004**: Area live lines equal the non-other-meaning kept-lines rows.

## Assumptions

- MG-1184's inventory, MG-1185's check and ratchet, and MG-1189's comment rules exist; MG-1083 is merged.
- Scripts with a dev-fixture command (from their tests or README) are listed in the plan; the parsed-code check of
  FR-005 covers the rest.
- Run manifests outside the repository are not changed; a script recorded only there is treated as pinned if the
  plan's search finds it.
