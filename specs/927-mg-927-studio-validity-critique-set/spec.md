# Feature Specification: `studio validity critique-set write|check` (MG-701 set in C++)

**Feature Branch**: `feat/mg-927-929-validity-sets` (spec directory `927-mg-927-studio-validity-critique-set`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: MG-927, Round 7 group G5b "Validity sets" (docs/lab/engineering/rounds/round7/round7-plan.md section G5b,
binding conditions (a), (b), (e), (f) I3). Port the MG-701 critique validation set generator and its check
(`scripts/experiments/validity.py` critique part, about 508 lines) into the Qt-free core behind a studio command,
proven equivalent to the Python on the committed set and planted inputs, with the generator independent of the
critique checker (research inventory review I3), checked by the new list-driven CTest
`governance.r7_generator_independence`.

## Clarifications

### Session 2026-12-07

Resolved by the agent with documented defaults (autonomous run, CLAUDE.md "never stop a run to ask"); reversible.

- Q: Which inputs does write take: fixed repository paths or explicit files? -> A: Explicit `--facts FILE`,
  `--templates FILE` and `--out DIR`; check takes `--set DIR` (holding facts.json, statements.jsonl, README.md,
  manifest.json) and `--templates FILE`. The manifest keeps the fixed repository-relative names of MG-701.
- Q: How is equivalence with the Python proven? -> A: By the committed MG-701 files (the Python's own output, frozen)
  as sha256-pinned expected bytes, plus the planted cases of the Python self-test with the Python's problem wording;
  the evidence log goes in the feature's equivalence.md (inputs: D committed set, P planted copies).
- Q: Does check return a non-zero exit when the set differs? -> A: No: a verdict of a check that ran is
  `result.outcome` (`matches` | `differs`) with exit 0, as every studio check; usage, input and parse errors keep
  their codes (2, 3, 4) and an impossible regeneration is 5.
- Q: Where does the "link graph" part of the independence check come from? -> A: The generator sources may not name a
  forbidden checker symbol (function or type name) even without its header; together with the transitive include
  graph this covers a dependency reached through a forward declaration.
- Q: Does the command echo statement texts? -> A: No; the result holds counts, hashes, problems and written-file
  records; the files themselves are the statements.

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Regenerate the frozen critique validation set (Priority: P1)

The research lead (or a later migrated E48 script) regenerates the MG-701 critique validation set from its stored
facts and the frozen template list with one studio command and gets exactly the committed files.

**Why this priority**: E48 (critique checker validity) scores against this set; the set must regenerate byte for byte
from C++ before the Python generator can be removed (Round 7 removal group).

**Independent Test**: Run `studio validity critique-set write` with the committed `facts.json` and template list into
an empty folder and compare the three written files with `tests/r6/critique/validation_set` byte for byte.

**Acceptance Scenarios**:

1. **Given** the committed `facts.json` and `critique_templates.json`, **When** `critique-set write --facts F
   --templates T --out DIR` runs, **Then** `statements.jsonl`, `README.md` and `manifest.json` in DIR are
   byte-identical to the committed MG-701 files, and the result reports 600 statements, the counts per label and per
   class, the set sha256 and each written file's sha256 and size.
2. **Given** an output folder that already holds the files, **When** write runs without `--overwrite`, **Then** it is
   refused with `studio.output.exists` (exit 7) and nothing is written.
3. **Given** a template list whose pools cannot produce a statement class (no facts of a kind), **When** write runs,
   **Then** it fails with `studio.validation.critique_set` (exit 5) naming the empty pool, and nothing is written.

---

### User Story 2 - Check a set folder against a fresh regeneration (Priority: P1)

The research lead checks that a critique set folder is intact: every file equals a fresh regeneration, the manifest
hashes match and each statement obeys its construction-label rule.

**Why this priority**: A silent edit of the set would invalidate E48; the check is the guard (today
`governance.r6_critique_validation_set`).

**Independent Test**: Run `critique-set check` on the committed folder (outcome `matches`), then on planted copies
(each planted defect reported).

**Acceptance Scenarios**:

1. **Given** the committed folder, **When** `critique-set check --set DIR --templates T` runs, **Then** the outcome is
   `matches` with zero problems (exit 0).
2. **Given** a copy with one changed label, an edited text, a removed statement, an altered number inside its
   precision, a wrong_bar at the true section, a wrong_direction equal to the fact, an invented name that is a registry
   id, one form family in a class, or a changed listed file, **When** check runs, **Then** the outcome is `differs`
   (exit 0) and the problems list holds the same problem text the Python check gives for that planted case.
3. **Given** a folder missing a listed file, **When** check runs, **Then** it fails with `studio.io.critique_set`
   (exit 3) naming the file.

---

### User Story 3 - The generator never depends on the critique checker (Priority: P1)

Research needs proof that labels come only from templates and stored facts, never from the critique checker or the
critique fault code it uses (inventory review I3).

**Why this priority**: A dependency would make E48 circular (the checker would validate itself).

**Independent Test**: `governance.r7_generator_independence` walks the include graph of the generator sources and the
symbols they name, fails on a planted dependency, and lists each generator in one line so G5a can add MG-924.

**Acceptance Scenarios**:

1. **Given** the generator sources, **When** the CTest runs, **Then** no header reached from them (transitively, inside
   the repository) is a forbidden checker header and no forbidden checker symbol is named; it prints OK.
2. **Given** a planted copy of a generator source that includes the critique fault header, and one that names a
   checker function without the header, **When** the CTest's self-test runs, **Then** each is reported.

### Edge Cases

- `facts.json` or the template list is not valid JSON: `studio.parse.critique_set` (exit 4).
- A template slot that a statement cannot fill (unknown placeholder): `studio.validation.critique_set` (exit 5).
- 1,000 draws without a new statement text for a template: `studio.validation.critique_set` naming the template.
- CRLF line endings in inputs are read as LF (as the Python `read_lf`).
- Paths never appear in the result; the manifest names files by their fixed repository-relative names.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `studio validity critique-set write` MUST regenerate `statements.jsonl`, `README.md` and
  `manifest.json` from a facts file and a template list with exactly the MG-701 rules: the seeded stream
  (xoshiro256** seed 20261203), pools, plan order, round-robin templates, up to 1,000 redraws per statement, surface
  forms, number formats, the Fisher-Yates shuffle and ids S-0001.., and the Python JSON layout of each file.
- **FR-002**: Labels MUST come only from the template list's class-to-label table; the generator MUST NOT read,
  include or call any critique checker, critique fault, matcher or splitter code.
- **FR-003**: `studio validity critique-set check` MUST report, as a list of problem strings in the Python wording: each
  file that differs from a fresh regeneration (first differing line and statement id), each listed file whose sha256
  differs from the manifest, and the statement rule problems of `crit_statement_problems` (counts, labels, source
  facts, stated numbers and precision, sections, directions, invented names, surface-form families and the 25%
  template share).
- **FR-004**: check outcome MUST be `matches` when there is no problem and `differs` otherwise, exit 0 in both cases.
- **FR-005**: The Python AST import scan and the git freeze-order check of the Python check MUST be replaced by
  `governance.r7_generator_independence` (FR-007) and stay out of the command (the studio launches no process).
- **FR-006**: Both commands MUST be registered once in the studio command table (both hosts) with the mg.studio.cli/1
  envelope, the exit-code table, a closed parameter schema, an output schema, catalog examples, the regenerated catalog
  page and the generated client wrapper; side effect `read` for check and `write` for write (files only, never the
  workspace); no song needed.
- **FR-007**: CTest `governance.r7_generator_independence` MUST check, for every generator in its list (one line per
  generator: name, source files, forbidden header patterns, forbidden symbols), the transitive repository include graph
  and the symbols named by the sources, fail on any hit, and run self-test cases with a planted include and a planted
  symbol that must each be reported.
- **FR-008**: The result MUST be canonical JSON (sorted keys, LF, shortest round-trip floats) and hold no clock, host
  name or absolute path.
- **FR-009**: Tests MUST use only the committed MG-701 set, hand-built and planted inputs; never registered evaluation
  inputs, never out/r6-holdout or its backup.
- **FR-010**: The equivalence evidence MUST be committed in the feature's `equivalence.md`: the inputs used with their
  classes (D: the committed MG-701 set and template list; P: the planted copies), the per-file comparison (identical
  or different) and the planted-case verdicts of old (Python) and new (C++).

### Key Entities

- **Facts file**: `midigenesis.r6.critique_facts.v1`, per song its sections and metric, located and direction facts.
- **Template list**: `midigenesis.r6.critique_templates.v1`: labels per class, counts, hedges, aliases, invented
  metric names, templates (id, class, kind, number format, forms, pattern), checker paths.
- **Statement**: id, song, text, class, label, forms, template, source_fact, stated number (number, precision, text),
  stated section, stated direction, stated metric.
- **Manifest**: `midigenesis.r6.critique_validation_manifest.v1`: files (path, sha256, size), counts, set sha256.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: write reproduces all three committed files byte for byte (3 of 3 sha256 equal, set sha256 equal to the
  committed manifest).
- **SC-002**: check reports 0 problems on the committed set and reports each of the 9 planted data defects of the
  Python self-test (9 of 9).
- **SC-003**: The independence check passes on the real sources and reports 2 of 2 planted dependencies.
- **SC-004**: `ctest -R "^(core\.r7_critique_set|cli\.r7_critique_set|governance\.r7_generator_independence)$"` passes.

## Assumptions

- The committed MG-701 files and the template list stay byte-unchanged (frozen; this feature only reads them).
- The two Python self-test cases about imports and path literals belong to the AST scan, which the independence CTest
  replaces (FR-005); they are covered by its planted cases.
- `critique capture` (one-time authoring from a binary) is not ported: it is not on any run path and needs a process
  launch; it stays in Python until the removal group decides.
- The Python remains until the removal group (MG-963..965); this feature does not edit it.
