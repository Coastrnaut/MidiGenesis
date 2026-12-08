# Implementation Plan: `mg_evidence op new-experiment/freeze` (MG-959)

**Branch**: `feat/mg-956-959-orchestration-3` | **Date**: 2026-12-08 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/959-mg-959-mg-evidence-op-new-experiment/spec.md`

## Summary

tools/evidence/op_experiment.cpp ports studio.py `experiment_dir`, `op_new_experiment` (PREREG_FIELDS, RUN_TEMPLATE,
fixtures.json), `prereg_fields` and `op_freeze` (refusal order, lock). The lock's `lint` comes from a seam,
`op::lintExperiment(folder, root, listed)` in op_lint.h, which returns no findings until MG-959b ports the scanner
(lead split, round7-plan.md section 11.1). The r6-new-experiment skill's scaffold and freeze steps name the executable.
Test evidence.r7_op_new_experiment compares scaffolds, refusals and locks byte for byte with studio.py on synthetic
roots.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: MG-956 op dispatcher and option parser; files.h; canonjson Pretty

**Storage**: docs/lab/experiments/NAME/ under the root (prereg.md, run.py, fixtures.json, results/, prereg.lock.json)

**Testing**: CTest `evidence.r7_op_new_experiment` (tests/r6/r7/op_check.py `--case new-experiment`, Python only, no
studio binary)

**Target Platform**: Windows x64 of record; Linux/macOS development

**Project Type**: command-line repository tooling

**Performance Goals**: none

**Constraints**: writes only the named experiment folder; never the registration files; text files LF, UTF-8

**Scale/Scope**: about 200 lines

## Constitution Check

| Principle | Status |
|---|---|
| II. Offline | Pass: no child starts; nothing networked. |
| V. Evidence | Pass: byte compare on synthetic roots; planted failing case. |
| VI. Honest quality | Pass: the lint seam is declared, MG-959 recorded only with MG-959b. |

No violations.

## Project Structure

```text
tools/evidence/op_experiment.cpp, op_lint.h (seam), op_verbs.cpp (verb table)
.claude/skills/r6-new-experiment/SKILL.md (steps 1 and 5 name the executable)
tests/r6/r7/op_check.py (case new-experiment), tests/evidence/CMakeLists.txt (evidence.r7_op_new_experiment)
```

## Research condition 10 and 5

Keys read: fixtures.json `fixtures` (optional, default []), each fixture's `path` (required: KeyError is op.internal
exit 1 as studio.py) and `sha256` (optional, null never matches). prereg.md fields by the `- **Field**: value` line
rule. Refusals: op.scaffold.name (7), op.io.no_experiment (3), op.freeze.frozen, op.freeze.field_missing,
op.freeze.cost_not_offline, op.freeze.fixture_hash (7).

## Path map (rule 5.3)

| Old path | New command | Tests | Code-identity fields |
|---|---|---|---|
| `studio.py op new-experiment\|freeze` | `mg_evidence op new-experiment\|freeze` | evidence.r7_op_new_experiment | none |

## Complexity Tracking

| Item | Why | Simpler alternative rejected |
|---|---|---|
| Lint seam with no findings until MG-959b | lead split under cycle-time rule 7 | porting the Python AST lint here (about 4 h, over the 3 h rule) |
