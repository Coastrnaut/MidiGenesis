# Implementation Plan: Independent theory oracle, part a (MG-1049, F34-a)

**Branch**: `round8/mg-1047-1050-oracles` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1049-mg-1049-theory-oracle-key-finder-voice/spec.md`

## Summary

Port the clean-room Python theory reference (`scripts/experiments/theory_reference/theory_reference.py`, reference
version 3: definitions 1 and 2 with amendments A1/A2) rule by rule to a new standard-C++ oracle `mg_oracle_theory`
in `tests/oracles/theory/`, with tables typed from the definitions text, the same `check` command, the same
`mg.theory.reference_result/1` output (compact sorted JSON emulating Python's float repr and `round(x, 12)`) and the
same exit codes. Add a native protocol file, hand goldens for AC01-AC04 written before the code, planted wrong
expectations, four test-only mutation switches and a CMake driver (CTest `oracle.theory_contract`, judged by exit
code). Append the theory folder and header names to the independence guard after MG-1047 and MG-1048 (S18). No
product or Python file changes; parity with the Python reference and the E51/E52 boundary are MG-1050.

## Technical Context

**Language/Version**: C++20, standard library only; CMake 3.25 script mode
**Primary Dependencies**: `tests/oracles/metric_family/json.cpp` (oracle-side JSON reader); MG-1047's strict-folder
guard rules and the canonical-number helpers it writes are NOT shared (each oracle keeps its own writer; see research R4)
**Storage**: `tests/oracles/theory/` sources, `PROTOCOL.md`, `constants.txt`, `contract/` (notes files, expected
files, planted expectations, manifest), planted guard folder `tests/oracles/planted/strict_theory_header/`
**Testing**: CTest `oracle.theory_contract` (new); `governance.oracle_independence` (one more planted case);
targeted `^(governance|docs)\.`, `^oracle\.`, `core.r6_theory_voice_checkers` (unchanged, must stay green)
**Target Platform**: Windows x64 of record; Linux/macOS build the same code (`-ffp-contract=off`)
**Project Type**: test oracle (tests/ tree)
**Performance Goals**: contract run within the 300 s test timeout; the oracle handles one passage per process
**Constraints**: no reading of `src/theory/**`, `src/analysis/key_estimate.cpp`, product theory headers or
`src/cli/studio_theory.cpp` (FR-004); goldens before code; Python reference untouched
**Scale/Scope**: about 1,000 lines of C++ (11 rules, key procedure, version 2 bookkeeping, pre/1, sep/1), about 24
goldens, 4 mutation switches

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Native toolchains | Pass: portable C++20 and CMake; moves an oracle off Python (owner rule "Round 8 all C++"). |
| II Offline, deterministic | Pass: no randomness, clock or network; same input gives byte-identical output. |
| IV Verified correctness | Pass: hand goldens, negatives and mutations. |
| V Test-first with evidence | Pass: goldens and planted rows first (tasks Phase 2); logs in the feature's evidence folder. |
| VI Honest quality | Pass: ambiguous/undefined keys and unknown chords reported, never invented. |
| VII Provenance | Pass: definitions sections and sources cited per function; protocol file records reads. |
| Product untouched | Pass: no `src/`, `include/`, `scripts/experiments/` or `tests/r6/theory/` change. |

Post-design re-check: unchanged, Pass.

## Project Structure

### Documentation (this feature)

```text
specs/1049-mg-1049-theory-oracle-key-finder-voice/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/oracle-theory-cli.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tests/oracles/theory/
├── main.cpp            # CLI (check, --profile, --definitions, --performed, test-only --plant), exit codes
├── passage.h/.cpp      # mg.theory.notes/1 validation, voices, pre/1 (V13), sep/1 (V7)
├── voice_rules.h/.cpp  # parallels, hidden outer, crossing, dim-to-P5 (v2), spacing, range (defs 3-8, V-sections)
├── tonal_rules.h/.cpp  # chord spans, leading tone and seventh (v1 and v2), cadences (defs 9-11, A1, A2)
├── key.h/.cpp          # pitch-class vector, profiles (defs 12.1), Pearson, ranking and ties (12.2, 12.3)
├── pyout.h/.cpp        # result writer: sorted compact JSON, Python float repr, round(x, 12), CPython 3.12 sum()
├── PROTOCOL.md         # native protocol (authorship, read / not read, R2 case + key.estimate exception, disclosed shared derivations, as retired, not-in-oracle table, divergence)
├── constants.txt       # cited-constant allow-list (expected empty: no 8+ digit literals)
├── Register.cmake, TheoryContract.cmake
└── contract/
    ├── README.md
    ├── cases.txt       # case | notes file | definitions | profile | expected file | plant (optional)
    ├── notes/*.json    # hand-built mg.theory.notes/1 passages
    ├── expected/*.json # hand-written expected fields + absent rules + working
    ├── planted/*.json  # wrong expectations (one field changed)
    └── manifest.sha256
tests/oracles/planted/strict_theory_header/  # planted include of key_estimate.h from a local stub
tests/oracles/CMakeLists.txt                 # include theory/Register.cmake; planted target
cmake/OracleIndependence.cmake               # theory names, theory comparison file set (S18: after MG-1047, MG-1048)
tests/oracles/OracleIndependenceTest.cmake   # require mg_oracle_theory; count the new planted case
```

**Structure Decision**: a new oracle folder `theory/`, one source file per definitions area so each cites its
sections; the writer emulates Python output so MG-1050 can compare bytes.

## Complexity Tracking

None.
