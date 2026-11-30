# Implementation Plan: MG-285 Human evaluation study

**Branch**: `worktree-agent-ace1233ba474d8409` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Deliver the owner-run study package and a verified analysis pipeline; the study itself is owner-blocked.

1. `include/midigenesis/analysis/paired_stats.h` + `src/analysis/paired_stats.cpp` (namespace `mg::stats`, Qt-free,
   reused by MG-286/287): exact Wilcoxon signed-rank (zeros dropped, mid-ranks, exact tied null distribution by
   dynamic programming over doubled ranks; normal approximation with tie correction only above 300 non-zero pairs,
   flagged), Holm step-down with adjusted p and fixed family (not-run cells p = 1), matched-pairs rank-biserial
   r = (W+ - W-) / (W+ + W-), percentile bootstrap CI of r (pairs resampled, RandomStream seed, Hyndman-Fan
   definition-7 quantiles), mean/median helpers.
2. `include/midigenesis/analysis/human_study.h` + `src/analysis/human_study.cpp` (namespace `mg::study`): study
   scales (R1/R2 preregistered, X1..X5 exploratory per-stimulus, U1..U5 usability per session), extended rating
   forms built on an MG-284 `blind::StudyPackage` with a consent line, strict form import, rating data with
   provenance (`owner-run` / `synthetic-test` / `mixed`), rater combination (mean; median sensitivity),
   preregistered analysis over declared comparisons and family, canonical JSON report with limitations and the
   "not human evidence" label, synthetic data generator (always `synthetic-test`), Monte Carlo power simulation.
3. `tests/tools/study_tool.cpp` (Qt-free, every preset): `analyze`, `power`, `synthetic-demo`, `signed-rank`
   (oracle hook). `tests/oracles/study_stats_oracle.py`: independent stdlib recomputation (brute-force 2^n sign
   enumeration, Holm, r) -> CTest `oracle.study_statistics`.
4. Protocol documents (new files only for the preregistration): `docs/protocol/preregistration-v2.json` (draft,
   predecessor 1: rater combination, exact-test details, Holm family, bootstrap details, exploratory and usability
   scales with outcomes O8..O12 as exploratory, sample-size justification) + appended draft index entry (v1 entry
   byte-identical); `docs/protocol/human-study/` (README with information sheet, consent text, instructions,
   questionnaire, usability questionnaire, session plan, analysis, sample size; `status.json` owner-blocked).
   `scripts/protocol_check.py` gains a status-record check (owner-blocked/pending must carry no data), with negative
   tests in `tests/scripts/test_protocol_check.py`.
5. Tests: QtTest `test_human_study` and `test_paired_stats`; Qt-free `core.evaluation_standalone`.
6. Register: S114 Wilcoxon (1945), S115 Efron (1979), S116 Kerby (2014) added; Holm (1979) stays unregistered
   (no verifiable record), procedure defined explicitly.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Python 3 stdlib for governance and oracle

**Primary Dependencies**: mg_core (`blind::StudyPackage`, RandomStream, Json, fs helpers); no new third-party code

**Storage**: study folder files from MG-284 plus `forms-extended/<rater>.csv`; reports as JSON

**Testing**: QtTest unit tests, Qt-free standalone check, Python oracle, protocol checker negative tests

**Target Platform**: Windows x64 native

**Project Type**: core library + developer tool + protocol documentation

**Performance Goals**: exact test for n = 30 in microseconds; 10 000 bootstrap resamples of 30 pairs < 50 ms Release

**Constraints**: no participant data, no holdout read, v1 files untouched, human evidence pending

**Scale/Scope**: 2 headers, 2 sources, 1 tool, 1 oracle, 3 tests, protocol docs

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: seeded bootstrap/simulation, no network |
| III Modular engines | Pass: new analysis modules; MG-284 API unchanged |
| IV Locks / MIDI | N/A |
| V Test-first | Pass: red log `.autonomy/evidence/MG-285/red-phase-build.log` |
| VI Honest quality | Pass: no human data; synthetic labelled; status owner-blocked; power labelled as simulation |
| VII Provenance/privacy | Pass: no personal data fields; consent line; v1 frozen; sources registered |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/analysis/paired_stats.h
include/midigenesis/analysis/human_study.h
src/analysis/paired_stats.cpp
src/analysis/human_study.cpp
tests/unit/test_paired_stats.cpp
tests/unit/test_human_study.cpp
tests/core_standalone/evaluation_check.cpp
tests/tools/study_tool.cpp
tests/oracles/study_stats_oracle.py
tests/CMakeLists.txt                       # tool, standalone check, oracle registration
scripts/protocol_check.py                  # + human-study status check
tests/scripts/test_protocol_check.py       # + negative cases
docs/protocol/preregistration-v2.json      # new draft
docs/protocol/index.json                   # + v2 draft entry (v1 entry unchanged)
docs/protocol/human-study/README.md
docs/protocol/human-study/status.json
docs/protocol/protocol.md                  # table rows for v2 and human-study
docs/research/{sources.json,source-register.md,round2-musical-intelligence.md}
```

## Complexity Tracking

None.
