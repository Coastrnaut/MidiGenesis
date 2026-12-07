# Implementation Plan: Migrate E63 and E57 to the CLI with their equivalence proofs

**Branch**: `feat/mg-935-937-migration-wave2` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/936-mg-936-migrate-e63-e57-to-cli/spec.md`

## Summary

E63 (387 lines) and E57 (349 lines) share one scoring rule (realised key, tempo and metre from `studio adherence`,
judged against prompt attributes). Both become step lists that record the old studio calls through the MG-909 recording
step and write steps.json; `mg_evidence entry analyze --entry E63|E57` reads the listed recorded files and computes
everything the old scripts computed, with the MG-923 attribute rule (`labAttributeVerdicts`, `attributeKeyMet`) and the
G7a statistics in process. A shared helper file in the entry folder holds what both entries need (adherence reading,
the Sattolo derangement over Python `random.Random`, key-miss classes, the neutral plan text). E57's random-plan
candidates come from `mg_evidence entry step --entry E57 --step random-plans`; the attempt loop stays in Python.
Equivalence: E63 on D (tuning prompts and dev seeds) and P; E57 on S and P (synthetic fixture cells); reports
equivalence/e63.md and e57.md.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja agent preset); Python 3.12 step lists (`python -I` in tests)
**Primary Dependencies**: M1 entry command and recorded reader (D1-D9); MG-907 equiv; MG-909 recording; MG-923 core
(include/midigenesis/analysis/brief_adherence.h: labAttributeVerdicts, attributeKeyMet, attributesFromBriefTargets);
G7a stats (wilson, wilcoxonSignedRank, hodgesLehmann, holm, quantile7, mean) and mg::RandomStream (two-set bootstrap
draws `range(0, n-1)` as stats.RandomStream); PyRandom (include/midigenesis/analysis/py_random.h) for the derangement
and random plans
**Storage**: run folder files; no database
**Testing**: CTest `research.r7_equiv_e63`, `research.r7_equiv_e57` (shared entry test program plus equivalence steps),
`research.r6_e63`, `research.r6_e57` (load path only)
**Target Platform**: Windows x64; portable C++
**Project Type**: CLI tooling plus experiment scripts
**Performance Goals**: bounded runs (E63: 2 prompts per source, 1 seed; E57: 2 random plans) and planted cases within
900 s
**Constraints**: byte-identical run files; offline; no provider call; never sealed briefs, out/r6-holdout or backup
**Scale/Scope**: about 2 x 100 lines of Python; about 900 lines of C++ (e63.cpp, e57.cpp, attributes_common.*)

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | pass |
| II Offline, deterministic core | pass: no network; seeded Python-compatible generators only |
| III Modular, safe integrations | pass: no provider path; LLM arms only from recorded/synthetic cells; mocks never real models |
| IV Verified MIDI correctness | pass: realisation stays in the studio |
| V Test-first, evidence-backed | pass: pinned, refusal, key-presence and equivalence tests; reports |
| VI Honest claims | pass: E57 stays descriptive (no test, no p); S estimates not reported |
| VII Provenance and privacy | pass: sealed briefs by id only; no absolute paths |

Post-design re-check: unchanged (pass).

## Project Structure

### Documentation (this feature)

```text
specs/936-mg-936-migrate-e63-e57-to-cli/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/entry-e63.md, contracts/entry-e57.md
└── checklists/requirements.md, review.md
```

### Source Code (repository root)

```text
tools/evidence/entries/attributes_common.h/.cpp  # adherence reading, Sattolo derangement, key-miss classes, neutral plan
tools/evidence/entries/e63.cpp                   # E63 constants and analysis
tools/evidence/entries/e57.cpp                   # E57 constants, random-plans step and analysis
scripts/experiments/e63/analysis.py, scripts/experiments/e57/analysis.py   # step lists
tests/evidence/entries/e63/, e57/                # real captures, planted recorded files, expected outputs
tests/evidence/entries/test_entries.cpp          # E63/E57 cases
tests/r6/e63/test_e63.py, tests/r6/e57/test_e57.py  # load path only
docs/lab/engineering/rounds/round7/equivalence/e63.md, e57.md
```

**Structure Decision**: two entry files plus one shared helper in the M1 entry folder; no studio command changes.

## Complexity Tracking

| Violation | Why Needed | Simpler Alternative Rejected Because |
|---|---|---|
| `entry step --step random-plans` (a second entry verb for E57) | the random draw is computation and belongs in C++, while the attempt loop branches on studio exit codes | generating plans in Python keeps logic in the script; recording every attempt up front breaks the adaptive loop |

## Implementation revision (2026-12-07)

Reversible lead decisions taken at implementation; they replace the parts of this plan they name (contracts and
research.md carry the same note, tasks.md marks the superseded tasks):

1. **No `entry step` subcommand** (removes the Complexity Tracking row above). E57's `random_plan` draw stays in the
   step list as input preparation (the attempt loop branches on studio exit codes, and the draw is the old code line for
   line, so the plans and their order are unchanged), as do the corpus.py loader, the holdout check and the sealed-brief
   lookup. All analysis (rows, verdicts, statistics, outcomes, run files) is in C++.
2. **Exactly the old studio calls in the old order**: the step list keeps the old temp names and branches; the C++ reads
   the calls by their MG-909 call numbers listed in steps.json and reclassifies crash, timeout and refusal from the
   listing's exit and envelope with the old rule.
3. **No `--root` option**: steps.json `context.root` is `os.path.relpath(ctx.root, ctx.out_dir)`; the step list passes
   the sidecar attribute rows (E57 `attrs`, E63 per-unit text attributes and the check rows' full rows) in steps.json.
   Sealed brief text is never written to steps.json or any run file.
4. **Override refusal code** `entry.validation.override_fixed` (exit 5), as the M1 entries.
5. **MG-923 functions only where byte-identical**: `analysis::attributeKeyMet` (corpus.key_met) and
   `analysis::kLabNeutralPlan`; the tempo/metre verdicts, key-miss classes, Wilson share and Sattolo derangement are
   ported literally into the header-only `tools/evidence/entries/attributes_common.h` (no new .cpp, no CMake change).
6. **Tests in Python entry tests** (`tests/r6/e63/test_e63_entry.py`, `tests/r6/e57/test_e57_entry.py`, run by the
   registered `research.r7_equiv_e63/e57`) instead of `tests/evidence/entries/test_entries.cpp` and
   `equiv_entry.cmake`: the P cases run the oracle and the step list on two runner contexts with the old tests'
   simulated studios (tests/r6/runner/entry_sim.py), the S case runs both through the runner on planted roots.
