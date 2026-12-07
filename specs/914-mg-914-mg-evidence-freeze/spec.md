# Feature Specification: `mg_evidence freeze check/write`: entry parser, add-only frozen.json and multiplicity registry

**Feature Branch**: `feat/mg-913-916-corpus-runner-build` (spec directory `914-mg-914-mg-evidence-freeze`)

**Created**: 2026-12-07

**Status**: Draft

**Input**: MG-914, Round 7 group G6, engineering amendment `round7pre1206` (owner 2026-12-06: "change of plans, i want
to execute all of round 7 before running the freeze and experiments"; "Yes, amend both"). Plan:
docs/lab/engineering/rounds/round7/round7-plan.md section 6 (G6), equivalence checklist section 5 row O1. The
experiment freeze (scripts/experiments/freeze.py) records the sha256 of every experiment entry and of the claim-table
rules in frozen.json, add-only, and regenerates the multiplicity registry. This feature moves that logic into the
mg_evidence tool, so MG-963 can make freeze.py a thin wrapper. Predecessors: MG-906 (mg_evidence skeleton, on main) and
MG-903 (the C++ entry-sizing power code, group G7b).

## Clarifications

### Session 2026-12-07

Autonomous run: recommended defaults, nothing asked.

- Q: Which exit code does a failed check give? → A: 7 (refused), as freeze.py; the result still carries the problem
  list and text mode prints freeze.py's lines (FR-003).
- Q: Does `freeze write` print the result or the messages? → A: Text mode prints freeze.py's message lines (nothing
  when nothing changed); `--json` gives the envelope with the messages in result.messages (FR-004, FR-007).
- Q: Is a dry-run write offered? → A: No; freeze.py has none. Tests run write on a copy of the repository files in the
  test's work folder (FR-009).
- Q: How is the power gate's verdict text obtained before MG-903 is on main? → A: It is not: implementation of the
  write power gate waits for MG-903; the parity test compares texts with stats.py's freeze_problem (Assumptions).
- Q: What does `governance.r7_freeze_parity` need when Python is absent? → A: It is registered only when Python 3 is
  found (as the other parity tests); `evidence.r7_freeze` needs no Python (pinned expected outputs) (FR-010).

## User Scenarios & Testing *(mandatory)*

### User Story 1 - Check the freeze (Priority: P1)

The runner, the release and research's merge check need to know that every experiment entry, the claim-table rules and
the multiplicity registry are unchanged since the freeze, with the same problem lines freeze.py prints.

**Why this priority**: every run of record and every merge before the freeze depends on `freeze --check` (equivalence
condition 1).

**Independent Test**: run `mg_evidence freeze check` and `freeze.py --check` on the repository and on planted copies and
compare exit codes and problem lines.

**Acceptance Scenarios**:

1. **Given** the repository, **When** `mg_evidence freeze check` runs, **Then** it prints `frozen: OK`, exits 0 and the
   result lists the entry count and no problems, as freeze.py --check.
2. **Given** a planted copy with one changed byte in a frozen entry, **When** it runs, **Then** it exits 7 and prints
   the same `error: Exx: entry sha256 ... != Index ...` and `!= frozen ...` lines as freeze.py.
3. **Given** a copy with an entry removed (Index row kept), **Then** the line `Exx: in the Index but no entry text`.
4. **Given** a changed claim-table rules file, a missing frozen.json or a hand-edited registry, **Then** the freeze.py
   problem line for each.

---

### User Story 2 - Write the freeze add-only (Priority: P1)

A new experiment entry is frozen by adding its hash; recorded hashes never change; a new entry that is underpowered,
names a bad claim family or (contrast) declares no equivalence margin is refused; the registry is regenerated.

**Why this priority**: the freeze is the preregistration; add-only is its integrity rule.

**Independent Test**: `freeze write` on copies of the repository and on synthetic entries files gives the freeze.py
exit code, messages and file bytes.

**Acceptance Scenarios**:

1. **Given** the unchanged repository copy, **When** `mg_evidence freeze write` runs, **Then** frozen.json and
   multiplicity_registry.json are byte-identical to before and it prints nothing, exit 0.
2. **Given** a synthetic new entry with adequate power and a valid family, **Then** `added Exx` and the registry
   message are printed and both files equal freeze.py --write's output byte for byte.
3. **Given** a new entry whose frozen n gives power below 0.8 (not precision-only), **Then** exit 7 with the freeze.py
   power refusal; files unchanged.
4. **Given** a new contrast entry without a family, with a non-Cxx-Rn family, a family not among its moves, a family
   on a non-contrast entry, a support predicate with two p-values, or a null branch without a margin, **Then** exit 7
   with the freeze.py reason.
5. **Given** a recorded entry whose text changed, **Then** exit 7 `Exx: entry sha256 ... != Index ...; not frozen` or
   the add-only refusal; files unchanged.
6. **Given** a registry change without a new entry and no deviation entry, or one that would change a recorded row or
   drop a family member, **Then** exit 7 with the freeze.py registry refusal.

---

### User Story 3 - Result p-value rules for the runner (Priority: P2)

The result check (MG-915) refuses adjusted p-values and p-values without a registry key, exactly as freeze.py's
result_p_problems, including the exemption of `catalog:<command>` arm labels.

**Why this priority**: shared by the result validation; owned here because it lives in freeze.py.

**Independent Test**: planted result objects give the freeze.py problem lists.

**Acceptance Scenarios**:

1. **Given** a result with `holm_p` anywhere, **Then** the adjusted-value problem at that path.
2. **Given** a key `catalog:adjust tempo` in an arms block, **Then** no adjusted-value problem.
3. **Given** a primary with two p-values, a p without a registry key, or a secondary p without an id, **Then** the
   freeze.py problem for each.

### Edge Cases

- An Index row whose entry text is missing; an entry text without an Index row (hash None).
- CRLF in the entries or rules file: hashed after CRLF -> LF, as freeze.py.
- frozen.json absent at write: a new record with schema, runner version, empty entries and the rules path.
- A registry deviation entry whose `new` hash equals the regenerated one: accepted by check and write.
- `--root` naming a folder without the experiments file: exit 3.

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: mg_evidence MUST offer `freeze check` and `freeze write` with `--root DIR` (default: the current
  directory, as the G1 commands resolve it; freeze.py defaulted to its own repository), the mg.evidence.cli/1 envelope and the R6-061 exits.
- **FR-002**: The entry parser MUST equal freeze.py: `## Exx` sections up to the next `## ` line with trailing newlines
  removed, Index rows, field lines `- **Name**: value`, weight, claim family (first word, `none`/`-` as none), moves,
  methods, fallback, support predicate, build configurations (default release), paper branches and margin.
- **FR-003**: `freeze check` MUST report the freeze.py problems in the same order and text; exit 0 with `frozen: OK`,
  exit 7 with one `error: <problem>` line each (text mode output byte-identical to freeze.py stdout).
- **FR-004**: `freeze write` MUST add new entries, record the rules hash once, refuse any change of a recorded value,
  refuse a new entry by the family, margin and power rules (power through the MG-903 C++ entry sizing, same verdicts
  as stats.py), regenerate the registry under the deviation and add-only rules, and write frozen.json and the registry
  byte-identically to freeze.py (indent 2, sorted keys, final LF); messages and exit codes equal.
- **FR-005**: Every refusal MUST leave frozen.json and the registry unchanged.
- **FR-006**: The result p-value rules MUST be available to MG-915 with freeze.py's paths and texts, including the
  `catalog:<command>` exemption.
- **FR-007**: The result of each command MUST be canonical JSON with a schema file under docs/cli/schema/
  (`mg.evidence.freeze/1`): action, outcome (`ok` | `refused` | `written`), problems or messages, entries count,
  repository-relative paths only.
- **FR-008**: The code MUST link mg_core only (no Qt, no network) and start no process.
- **FR-009**: Equivalence MUST be shown on the repository files (read-only check, write on a copy) and on synthetic
  entries files (S) and planted edits (P) only; no registered run, no holdout, no outcome data.
- **FR-010**: `governance.r7_freeze_parity` MUST compare mg_evidence with freeze.py on the repository (check) and on a
  copy (write leaves bytes unchanged) while freeze.py exists; `evidence.r7_freeze` MUST cover the planted cases of
  row O1 with expected outputs pinned from freeze.py.
- **FR-011**: freeze.py MUST stay unchanged in this feature.

### Key Entities

- **Entry**: id, text, sha256, Index sha256, fields, weight, family, moves, methods, fallback, support rule,
  configurations, paper branches, margin, confirmatory flag.
- **Frozen record**: schema `midigenesis.r6.runner_frozen.v1`, runner_version, entries {id: sha256}, claim_table_rules
  {path, sha256}, multiplicity_registry {path, sha256, deviations [{new, ...}]}.
- **Multiplicity registry**: schema `midigenesis.r6.multiplicity_registry.v1`, source, families (confirmatory Holm,
  exploratory BH), entries rows.

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: On the repository and on at least 4 planted edits (changed entry, removed entry, underpowered entry, bad
  family), check exit codes and problem lines equal freeze.py's in 100% of cases.
- **SC-002**: `freeze write` on an unchanged copy leaves both files byte-identical; on a synthetic new entry both
  written files equal freeze.py's bytes.
- **SC-003**: Every refusal case of row O1 leaves both files byte-unchanged.
- **SC-004**: `ctest -R "^(evidence\.r7_freeze|governance\.r7_freeze_parity)$"` passes on the Release build.

## Assumptions

- MG-903 provides the C++ entry sizing with stats.py's verdicts; implementation waits for it on main.
- freeze.py's oracle outputs for the planted cases are produced once by a scratch script and recorded in
  specs/914-mg-914-mg-evidence-freeze/equivalence.md; the parity governance test runs freeze.py live while it exists.
- freeze.py's Windows error-mode side effect is not part of the port (mg_evidence starts no process here).
- Known differences: `--root` defaults to the current directory (freeze.py: its own repository); the result p rules
  walk object keys in sorted order, so for an in-memory result whose keys are not sorted the problem order may differ
  from Python's (results written by the pipeline are key-sorted, so read-back order is equal).
