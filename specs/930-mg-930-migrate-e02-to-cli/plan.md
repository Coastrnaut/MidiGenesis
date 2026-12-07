# Implementation Plan: Migrate E02 plan ablation suite to the CLI with its equivalence proof

**Branch**: `feat/mg-930-934-migration-wave1` | **Date**: 2026-12-07 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/930-mg-930-migrate-e02-to-cli/spec.md`

## Summary

E02's 628-line analysis.py splits in two. The Python keeps only the step list: load the units, ablate every plan with
`studio mgl ablate`, then per unit, arm and seed run the studio calls (reproduce, snapshot, analyze form-score,
adherence, metrics, and for RT-C17-1 lab perturb plus adherence), each recorded by the MG-909 recording step, and write
one `steps.json` naming which recorded call belongs to which unit, arm, seed and step. Then it calls
`mg_evidence entry analyze --entry E02 --run <out_dir>` once. That C++ command reads only listed recorded files,
rebuilds the realisation rows and computes everything the old `summarise`, `offtarget`, `red_team_loop`,
`red_team_swap`, `raw_table`, `tempo_metre` and `counts` computed, with the Qt-free statistics of mg_core (MG-899,
MG-901, MG-902), and writes the run files byte for byte as the old script. `mg_evidence entry describe --entry E02`
is the single source of the registered constants. Equivalence is proven with `mg_evidence equiv run` (MG-907) on
development, synthetic and planted inputs, and class I intermediates; the report goes to
docs/lab/engineering/rounds/round7/equivalence/e02.md.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja agent preset), Python 3.12 for the step list (`python -I` in tests)
**Primary Dependencies**: mg_evidence_lib (MG-906 envelope, canonjson Python-compatible writer, MG-907 equiv), mg_core
statistics (experiment_stats*), MG-909 run_experiment.py recording step and helpers; studio commands `mgl ablate`
(MG-918), `lab perturb` (MG-919), `analyze form-score` (MG-920), the key-met rule of `lab attributes` (MG-923)
**Storage**: run folder files (JSON, recorded listing, recorded studio outputs); no database
**Testing**: CTest `research.r7_equiv_e02` (C++ test program plus a cmake -P equivalence step), existing
`research.r6_e02` (Python, load path only changed)
**Target Platform**: Windows x64 (runs of record); the code is portable standard C++ (Linux L-groups compile it later)
**Project Type**: CLI tooling (mg_evidence) plus an experiment script
**Performance Goals**: an equivalence dry run (3 dev songs x 2 seeds) finishes within the 900 s CTest timeout
**Constraints**: byte-identical run files; no Qt in mg_evidence; no outbound connection; never registered inputs or
the holdout; deterministic resampling only through the module's own MT19937 port
**Scale/Scope**: one entry; about 90 lines of Python, about 700 lines of C++ (entry common code shared with
MG-931..934 plus e02.cpp)

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | pass: built by the existing presets, no new toolchain |
| II Offline, deterministic core | pass: mg_core unchanged in behaviour; the entry code is deterministic (seeded MT19937 port) and offline |
| III Modular, safe integrations | pass: mg_evidence links mg_core and mg_ledger_lib only; Qt-free guard applies |
| IV Verified MIDI correctness | pass: no new MIDI reader; realised-note hashes and SMFs come from the studio |
| V Test-first, evidence-backed | pass: pinned, refusal and equivalence tests written with the code; the equivalence report is the evidence |

Post-design re-check: unchanged (pass).

## Project Structure

### Documentation (this feature)

```text
specs/930-mg-930-migrate-e02-to-cli/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/entry-e02.md
└── checklists/requirements.md, review.md
```

### Source Code (repository root)

```text
tools/evidence/entries/           # new (group M1): entry command, shared by MG-930..934
├── entry.h / entry.cpp           # `entry describe|analyze`, registry of entries, overrides mode, run-file writer
├── recorded.h / recorded.cpp     # MG-909 reader rules in C++ (listing, run id, sha256, refusal order)
└── e02.cpp                       # E02 constants and analysis
tools/evidence/CMakeLists.txt     # adds the entries sources to mg_evidence_lib (one block)
tools/evidence/commands.cpp       # registers the `entry` command (one line)
scripts/experiments/e02/analysis.py   # step list (50-120 lines)
tests/evidence/entries/           # new: test_entries.cpp (shared program), e02/ fixtures, equiv_entry.cmake
tests/r6/e02/test_e02.py          # load path only -> mg_evidence equiv export of the oracle revision
docs/lab/engineering/rounds/round7/equivalence/e02.md
```

**Structure Decision**: entry analyses live in mg_evidence under tools/evidence/entries/ (new files, disjoint from the
G1/G2/G6/OA files); only two registration lines touch shared G1 files.

## Complexity Tracking

| Violation | Why Needed | Simpler Alternative Rejected Because |
|---|---|---|
| A steps.json written by the script besides the recorded listing | the analysis must know which recorded call is which unit/arm/seed/step without re-deriving the Python control flow | re-deriving from argv strings would duplicate the step logic in C++ and break on any argv shortening |
