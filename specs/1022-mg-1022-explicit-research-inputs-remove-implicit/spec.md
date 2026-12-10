# Feature Specification: Explicit research inputs, no implicit docs defaults (MG-1022)

**Feature Branch**: `round8/mg-1018-1022-resources` (group G5; spec folder bound by `mg_ledger bind MG-1022`)

**Created**: 2026-12-09

**Status**: Draft (specify..analyze only; implement waits for the lead's go after Sat Dec 12 23:59 EST: WIN-tagged,
these readers are used by the RC1 runs)

**Input**: User description: "MG-1022 (Round 8 F07-4). Explicit research inputs: remove implicit docs defaults (corpus
attributes/holdout, stats power, theory fixtures); historical mode handed to F46. Acceptance R8F07-AC04 (part)."

Sources: round8-plan.md (MG-1022 entry), round8-master-plan.md R8F07-AC04 ("all required paths work without docs reads;
negative: planted doc dependency caught"). Dependency MG-1018 (resources tree).

## Clarifications

### Session 2026-12-09

Autonomous run (lead rule: no blocking questions); each answer is the recommended option, recorded as a reversible
default.

- Q: Which diagnostic code and exit does a missing input get? → A: `studio.usage.input_missing`, exit 2 (the studio
  maps `studio.usage.*` to the usage exit 2; a missing option is a usage error, not a validation of data).
- Q: Should the inputs get a default under resources/ instead of being required? → A: No; they are research data the
  caller owns (prompt sets, preregistration, evidence record, experiments table, definitions), so they are required
  options; a typed per-run record of them is F46 (MG-1042).
- Q: Does `corpus attributes --sources` (default scripts/experiments/corpus_sources.json) change? → A: No; it is not a
  docs default. Only the docs defaults listed in FR-001 change (8 inputs over 6 commands).
- Q: Which files does the docs-reads check scan? → A: src/analysis/corpus_attributes.cpp, corpus_holdout.cpp,
  corpus_taxonomy.cpp, include/midigenesis/analysis/corpus.h, src/cli/studio_corpus.cpp, studio_stats_power.cpp and
  studio_theory_fixtures.cpp; a wider product scan belongs to F42 (R8F42-AC02).
- Q: Is `--evidence-build` required by `corpus holdout-verify` even when the holdout has no unseal record yet? → A: Yes,
  always required (one rule per command; the refusal comes before any holdout file is touched). SC-002 counts 8 cases:
  3 for corpus attributes, 1 each for holdout-verify, taxonomy and stats power `--entry`, and `--definitions` for theory
  fixtures check and write-manifest.

### Session 2026-12-10 (implement findings, lead's go; reversible lead decisions)

- Q: `theory fixtures check-definitions` read the same docs definitions file (one shared reader with check and
  write-manifest); keeping it would leave the docs constant in the product (FR-003). → A: check-definitions takes the
  same required `--definitions FILE`; SC-002 counts 9 cases (contract row added). `generate` keeps its optional
  `--definitions` (it only changes the digest the labels carry).
- Q: Fields that record the given input path cannot be byte-equal between a root with `inputs/` and the reference root
  with docs locations. → A: `corpus taxonomy` records `inputs.p1.path` (root-relative, in stdout, the JSON file and the
  markdown) by design; SC-001 compares that field as the given path and everything else byte for byte. `corpus
  attributes` stdout names no input path (each sidecar's `source_file` is the given path relative to root, unchanged
  bytes when the old path is given); with synthetic sidecars both roots report `differs` with equal output.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - A research command reads only the inputs it is given (Priority: P1)

A researcher runs a studio research command (corpus attributes, corpus holdout-verify, corpus taxonomy, stats power
entry form, theory fixtures check or write-manifest) against a scratch tree that has no `docs/` folder, naming every
input on the command line. The command works and never opens a file under `docs/`.

**Why this priority**: R8F07-AC04: the product's required paths must work without documentation; documents can then
move or be deleted (F43/F44) without breaking a research command.

**Independent Test**: each command run in a synthetic root without `docs/`, every input given explicitly from a folder
named `inputs/`, gives the same output as the same run with the inputs at their old docs locations.

**Acceptance Scenarios**:

1. **Given** a synthetic root without `docs/` and explicit input options for every input, **When** each of the six
   commands runs, **Then** it exits 0 (or its documented verdict exit) with output equal to the reference run.
2. **Given** the same commands, **When** they run, **Then** no file under `<root>/docs/` is opened (the synthetic root
   has none, and the reference run with a docs copy gives the same output).

---

### User Story 2 - A missing input is refused by name (Priority: P1)

A researcher forgets one input. The command does not fall back to a docs path; it refuses with a bounded diagnostic that
names the missing input and its option.

**Independent Test**: each command, run with one explicit input left out, exits with the usage/validation code and a
message naming that input's option.

**Acceptance Scenarios**:

1. **Given** `corpus attributes` without `--tuning-prompts`, **When** it runs, **Then** it refuses with
   `studio.usage.input_missing` and the text `missing input --tuning-prompts (tuning prompt set)`, writes nothing,
   and exits 2.
2. **Given** a docs file present at the old default location and the option left out, **When** the command runs,
   **Then** it still refuses (the old location is never consulted).

---

### User Story 3 - A planted docs dependency is caught (Priority: P2)

A developer adds a new hard-coded `docs/` path to one of these readers. A repository check fails and names the file and
the literal.

**Independent Test**: the check's planted case adds `"docs/lab/x.md"` to a copy of a reader and the check reports it;
the real tree passes.

**Acceptance Scenarios**:

1. **Given** the real tree, **When** the docs-reads check runs, **Then** 0 docs path literals are found in the product
   reader files it scans.
2. **Given** a planted reader with a `docs/` literal, **When** the check runs, **Then** it fails naming the file, line
   and literal.

### Edge Cases

- An explicit input path that names `out/r6-holdout` or its backup keeps the existing holdout refusal
  (corpus.holdout_path); tests never create, list or read the real holdout.
- `corpus taxonomy --p1 none` keeps meaning "no P1 file"; without `--p1` it now refuses instead of using the docs file.
- `theory fixtures` keeps the pinned version 1 definitions digest constant (a digest, not a docs read); only the file
  read for check/write-manifest becomes an explicit `--definitions` input.
- `stats power` direct forms (no `--entry`) need no file and are unchanged.
- Implicit inputs that are not docs stay as they are: the corpus source list (scripts/experiments/corpus_sources.json),
  the version 1 theory fixtures folder (tests/r6/theory/fixtures) and the pinned definitions digest.
- `--p1 none` is an explicit answer (no P1 file), not a missing input.
- Historical mode (reproducing a frozen RC1 command line that relied on the old defaults) is not provided here; it is
  handed to F46 (MG-1042 kit definitions), which records the explicit inputs per run.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: The six reader paths MUST take their research inputs only from explicit options: `corpus attributes`
  (`--tuning-prompts`, `--holdout-prompts`, `--preregistration`), `corpus holdout-verify` (`--evidence-build`),
  `corpus taxonomy` (`--p1 FILE|none`), `stats power --entry` (`--experiments`), `theory fixtures check`,
  `check-definitions` and `write-manifest` (`--definitions`; check-definitions added 2026-12-10).
- **FR-002**: A missing explicit input MUST be refused before any input or holdout file is opened, with `studio.usage.input_missing`, the message
  `missing input --<option> (<what>)` (all missing inputs listed in option order), exit 2, and no output files.
- **FR-003**: The reader paths in FR-001 MUST NOT open any file under `<root>/docs/` unless the caller names it; the
  docs path constants are removed from the product source.
- **FR-004**: The CLI and MCP schemas of the six commands MUST describe the new options as required (or required with
  their entry form) and stop naming docs defaults.
- **FR-005**: The in-repository callers (experiment scripts, CMake tests, the runbooks' command lines) MUST pass the
  inputs explicitly so their outputs are unchanged.
- **FR-006**: A repository check MUST scan the reader source files for `docs/` path literals and fail with file, line
  and literal; a planted case proves it; the test gets a dispositions row.
- **FR-007**: Tests MUST use synthetic or planted inputs only; nothing reads `out/r6-holdout` or its backup.

### Key Entities

- **Explicit input**: option name, human description, required-ness, the command it belongs to.
- **Reader file set**: the 7 product source files listed in Clarifications.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: 6 of 6 commands give reference-equal output in a root without `docs/` with explicit inputs (reference-
  equal: the same exit code, stdout and written files byte for byte as a run of the same build on a synthetic root that
  holds the same input files at their old docs locations and names them with the same options; a field that records
  the given input path, taxonomy `inputs.p1.path`, is compared as that path).
- **SC-002**: 9 of 9 missing-input cases (one per explicit input and command: the 8 of the contract table plus
  check-definitions) are refused by name with exit 2 and no files written.
- **SC-003**: 0 docs path literals in the scanned reader files; 1 of 1 planted literal caught.
- **SC-004**: every in-repository caller found by a search for the six command names passes its inputs explicitly
  (count recorded in tasks notes); their existing tests stay green.

## Assumptions

- Depends on MG-1018 (resources tree); no reader input moves into resources here (inputs stay research data supplied by
  the caller).
- The RC1 runs use the current binaries; this change is implemented only after the lead's go (Sat Dec 12 23:59 EST).
- Exit code 2 is the studio usage/validation code for a missing option.
