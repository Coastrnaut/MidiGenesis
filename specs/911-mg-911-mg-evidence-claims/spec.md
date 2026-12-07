# Feature Specification: `mg_evidence claims holm/table` and `mg_evidence tables render/drift`

**Feature Branch**: `feat/mg-910-912-evidence-pack` (spec directory `911-mg-911-mg-evidence-claims`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: MG-911, Round 7 group G2 (mg_evidence pack), amendment `round7pre1206`. Predecessors MG-902 (the C++
port of stats.py `holm`, on main) and MG-908 (G1 mg_evidence core). Ports of scripts/experiments/evidence.py
`claims holm` and `claims table` (MG-820), `tables` (MG-821) and `drift-check` (MG-824), with the parts of freeze.py
they read (entry parsing `load`, `rules_sha256`, `read_frozen`). Inside the group it reads the results registry build
of MG-912. Acceptance row of docs/lab/paper/v2/equivalence-checklist.md section 5: O8 (claim and family tables,
numbers.md, drift), on mock or dry-run development and synthetic inputs only (5.1). The release cases of O8 (a missing or altered
release file) belong to the orchestration group's `release check`. The Python stays the oracle until
the removal features; this feature adds no caller switch.

## Clarifications

### Session 2026-12-07

Autonomous run: each question resolved with the documented default (lead rule "never ask"); nothing asked.

- Q: In which order are entries, family members and reasons listed? → A: In experiments-file order (the order of the
  first `## Exx` heading of each entry, as Python's dict keeps it), never sorted by id; families sorted by name and
  inventory reasons in inventory order, as Python (FR-001, FR-003).
- Q: Which root and default folders do the commands use? → A: `--root DIR`, default the current directory (G1
  convention); defaults below the root: evidence-release/ for claims, evidence-release/tables/ and
  evidence-release/family-table.json for tables, docs/lab/paper/manuscript.md and evidence-release/tables/ for drift;
  `tables drift` gains `--root` (Python takes its script's repository) (FR-001, FR-006, FR-007).
- Q: How are numbers formatted where Python uses `%.6g` (claim-table.md) and `Decimal(repr(v))` (fragments)? → A:
  Exactly as Python: `%.6g` with Python's exponent form (`1e-05`), and half-even quantisation of the shortest
  round-trip decimal string of the float (the same digits Python's repr gives); integers in numeric columns are
  quantised the same way (FR-003, FR-006).
- Q: Is the result printed by the claims and tables commands compared byte for byte with Python's stdout? → A: No;
  results are compared as canonical JSON (Python prints `json.dumps(sort_keys=True)` there); written files are
  compared byte for byte (FR-008, FR-009).
- Q: Does any command read the multiplicity registry? → A: No command of this feature reads or writes it; the test
  hashes it with frozen.json, the rules, the experiments file and the inventory before and after each run to show it
  stays byte-unchanged (FR-005, SC-004).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Family table and claim table (Priority: P1)

Research and release assembly adjust each claim family once over its preregistered members (members without a run
count with p = 1 and are named) and once across all registered primaries, then give every inventory reason its
before and after status by the frozen claim-table rules and count the reasons newly backed against six.

**Why this priority**: the claim table is the paper's verdict; one changed digit or status is a different paper.

**Independent Test**: On planted roots (a synthetic experiments file, frozen.json, claim-table rules, inventory and
result folders with support, null, contrary, not_estimable, not_run and missing members), run `mg_evidence claims
holm|table` and evidence.py `claims holm|table` on two copies; compare family-table.json, claim-table.json and
claim-table.md byte for byte.

**Acceptance Scenarios**:

1. **Given** a planted root, **When** `claims holm` runs, **Then** family-table.json is byte-identical to Python's,
   with not_run, not_estimable and missing members at p = 1 and named in `p1_named`, and the result equals Python's
   (outcome `family_table_written`, families, round_level_m).
2. **Given** that family table, **When** `claims table` runs, **Then** claim-table.json and claim-table.md are
   byte-identical to Python's (statuses `measured: contrary`, `newly backed`, `measured: null`, `measured: not backed
   after Holm`, `untested`; unknown reasons; round-level count, threshold and met).
3. **Given** claim-table rules that differ from frozen.json, a missing rules or frozen file, a results-registry
   problem, or a family table made under other rules, **When** either command runs, **Then** it refuses with the
   same exit code (3 or 5) and message as Python, and writes nothing.
4. **Given** any run of these commands, **When** it ends, **Then** scripts/experiments/multiplicity_registry.json,
   frozen.json and the claim-table rules are byte-unchanged (read only).

---

### User Story 2 - Results v2 table fragments and inline numbers (Priority: P1)

Research renders the Results v2 tables from the result files, the experiments file and the family table, one marked
Markdown fragment per table spec plus numbers.md, to paste into the manuscript.

**Independent Test**: On planted roots with table specs (all entries, a list of entries, every column field, places
0..6, published numbers) run `mg_evidence tables render` and evidence.py `tables`; compare every written file.

**Acceptance Scenarios**:

1. **Given** a planted root and family table, **When** `tables render` runs, **Then** every fragment and numbers.md
   is byte-identical to Python's (half-even rounding at each column's places from the shortest decimal form, p below
   0.001 as `< 0.001`, missing as `-`, intervals only for sampling weights, the re-analysis label, the fragment's
   sha256 marker).
2. **Given** planted defects (no table-spec folder, a spec with the wrong schema, an id that is not its file name, an
   unknown entry, an unknown field, a numeric column without places, a published number that is not a column, two
   specs publishing one number with different places, a family-table p_raw that differs from the result), **When**
   render runs, **Then** each refuses with the same exit code and message as Python.
3. **Given** an output folder under docs/lab/paper/, **When** render runs, **Then** it refuses (exit 2) as Python
   does.

---

### User Story 3 - Manuscript drift check (Priority: P2)

Before release, research checks that every marked table region and inline number of the manuscript equals its
rendered fragment, lists numerals typed by hand inside marked results sections and reports marker coverage.

**Independent Test**: On a planted manuscript and rendered fragments, run `mg_evidence tables drift` and evidence.py
`drift-check`; compare the reports.

**Acceptance Scenarios**:

1. **Given** a manuscript whose marked regions equal the fragments, **When** drift runs, **Then** outcome `clean` with
   the same coverage and region counts as Python.
2. **Given** planted edits (a changed number, a changed table line, an unclosed table, an unmarked numeral in a
   results section, no marker at all), **When** drift runs, **Then** outcome `drift` (or the warning) with the same
   items (kind, line, marker, manuscript, rendered) as Python.
3. **Given** a missing manuscript, a missing tables folder, a table or number with no rendered fragment, **When** drift
   runs, **Then** exit 3 as in Python; the manuscript is never written.

### Edge Cases

- A family with members that all ran null, a family with no run member, a family whose only support fails Holm.
- A support predicate without a `holm_p < X` bound (threshold 0.05).
- Reasons named by entries but absent from the inventory (listed as unknown reasons).
- Floats rendered in claim-table.md with Python's `%.6g`; booleans, lists and None in cells as Python's `_cell`.
- Values exactly at a half for rounding (half to even on the shortest decimal form, not the binary value).
- CRLF manuscripts and trailing spaces (normalised before comparison).

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: `mg_evidence claims holm [--root DIR] [--out DIR]` MUST write family-table.json (default folder
  `<root>/docs/lab/engineering/rounds/round6/evidence-release/`, root default the current directory) byte-identical to evidence.py `claims holm`: one Holm
  adjustment per family over every contrast member with that family (members in experiments-file order), one across
  all registered primaries, unrun members at p = 1 named in `p1_named`, thresholds from each support predicate.
- **FR-002**: The Holm adjustment MUST be the MG-902 C++ port of stats.py `holm`; no second implementation.
- **FR-003**: `mg_evidence claims table [--root DIR] [--out DIR]` MUST write claim-table.json and claim-table.md
  byte-identical to evidence.py `claims table` (inventory order, before status from column (e), after status by rule
  R2, entries per reason with role, unknown reasons, round-level count).
- **FR-004**: Both claims commands MUST refuse as evidence.py does: experiments file missing (3), rules or frozen file
  missing or rules hash not the frozen one (5), any results-registry problem (5), family table missing (3) or made
  under other rules (5).
- **FR-005**: No command of this feature MUST write scripts/experiments/multiplicity_registry.json, frozen.json, the
  claim-table rules, the experiments file, the inventory, result files or the manuscript.
- **FR-006**: `mg_evidence tables render [--root DIR] [--out DIR] [--family-table FILE]` MUST write one fragment per
  table spec and numbers.md (default folder evidence-release/tables/) byte-identical to evidence.py `tables`, with
  the same validation refusals, and refuse an output folder under docs/lab/paper/ (exit 2).
- **FR-007**: `mg_evidence tables drift [--manuscript FILE] [--tables DIR] [--root DIR]` MUST return the same report as
  evidence.py `drift-check` (outcome clean or drift, items, coverage, regions, warnings) and the same exit 3 refusals;
  it reads only.
- **FR-008**: Every command MUST use the mg_evidence envelope and exit table; result objects have schemas under
  docs/cli/schema/; the text printed without `--json` is evidence.py's stdout byte for byte (Python's one-line
  `json.dumps(sort_keys=True)` for claims and tables render, the pretty form for drift; lead decision at implement,
  reversible); `--json` gives the G1 envelope.
- **FR-009**: Equivalence MUST be shown by the CTest `evidence.r7_claims` (claims and tables in one oracle, lead
  decision at implement: tables render reads the family table claims holm writes) that builds planted
  roots from synthetic inputs only, run a short `python -I` oracle importing evidence.py on a copy, and compare written
  files byte for byte and results as canonical JSON; the tests also hash the read-only files before and after.

- **FR-010**: family-table.json and claim-table.json MUST use Python's `json.dumps(indent=2, sort_keys=True)` + LF
  (non-ASCII escaped, `allow_nan=False`); claim-table.md, fragments and numbers.md are UTF-8 text with LF.
- **FR-011**: The commands MUST link no Qt and no network library and start no process.

### Key Entities

- **Entry**: one experiments-file section with weight, family, moves, support predicate and its text hash.
- **Family table**: `midigenesis.r6.family_table.v1` (families with members, m, p1_named; round level).
- **Claim table**: `midigenesis.r6.claim_table.v1` and its Markdown page.
- **Table spec**: `midigenesis.r6.table_spec.v1` (id, title, entries, columns with field, heading, places; numbers).
- **Fragment**: marked Markdown table with its sha256; numbers.md with `r6:num` markers.
- **Drift report**: `midigenesis.r6.drift_check.v1`.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On every planted root of the test (at least 3 families covering all five member outcomes and a missing
  result), family-table.json, claim-table.json and claim-table.md are byte-identical to evidence.py's (100%).
- **SC-002**: Every fragment and numbers.md of the planted table specs (at least 3 specs, every field, places 0..6)
  is byte-identical; every planted refusal (at least 9 kinds) gives the same exit code and message.
- **SC-003**: Every planted manuscript edit (at least 5 kinds) gives the same drift report as evidence.py.
- **SC-004**: The read-only files have the same sha256 before and after every test run.
- **SC-005**: `ctest -R "^evidence\.r7_claims$"` passes, and the full Release suite stays green.

## Assumptions

- G1 (MG-906..909) is merged before implementation; MG-912's results-registry build lands in the same branch first.
- The experiments file, inventory and manuscript of the tests are synthetic (the repository's real files are only
  read by the existing Python checks, never as test inputs for outcomes).
- Rounding follows Python's `Decimal(repr(v))` (the shortest round-trip decimal), which mg_evidence's float writer
  already produces.
