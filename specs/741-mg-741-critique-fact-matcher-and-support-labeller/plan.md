# Implementation Plan: Critique fact matcher and support labeller

**Branch**: `feat/mg-721-741-stats-critique` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: specs/741-mg-741-critique-fact-matcher-and-support-labeller/spec.md (MG-741, R6-210)

## Summary

A deterministic matcher in mg_core beside the MG-723 splitter
(`include/midigenesis/orchestration/critique_check_match.h`, `src/orchestration/critique_check_match.cpp`, namespace
`mg::orch`). `matchCritique(statements, facts)` takes the splitter's `CritiqueStatement` records and a
`CritiqueFactSet` (metric, located and direction facts, section spans, optional post-change facts) and returns one
`CritiqueMatch` per statement: label (`supported`, `contradicted`, `unsupported`, `not_checkable`), reason, the fact
id used, stated and measured values and the locator. `critiqueMatchesJson` serialises canonically;
`critiqueFactSetFromJson` reads one song entry of the MG-701 facts.json shape. One Qt-free test program
`tests/r6/critique/matcher/matcher_check.cpp`, registered as `core.r6_critique_match` in tests/core/CMakeLists.txt:
planted cases of every label and reason, the frozen MG-701 set read through its manifest, the "constructed
contradicted or unsupported labelled supported" failure, byte identity, and comparison with the committed first-run
report `tests/r6/critique/matcher/validation-report.json`.

## Technical Context

**Language/Version**: C++20 (MSVC), CMake presets
**Primary Dependencies**: mg_core (core/json.h, sha256Hex, analysis/metric_registry.h) and the MG-723 splitter
(`critique_check.h`)
**Storage**: reads tests/r6/critique/validation_set/ (manifest, statements.jsonl, facts.json); writes the report to the
build tree (`<build>/r6_critique_match/validation-report.json`); the committed copy only with `--write`
**Testing**: `ctest --preset windows-msvc-release -R "^(core\.r6_critique_match)"` (agents: agent-ninja-release)
**Target Platform**: Windows x64
**Project Type**: core library + test
**Performance Goals**: 600 statements against ~5000 facts in under 1 s
**Constraints**: Qt-free, offline, no randomness, no tuning after the first scored run
**Scale/Scope**: ~300 lines matcher, ~350 lines test

## Constitution Check

| Principle | Status | How |
|-----------|--------|-----|
| I Native Windows toolchain | PASS | MSVC + CMake, mg_core only |
| II Offline deterministic | PASS | pure function of statements and facts; canonical JSON; zero connections, 0 USD |
| III Modular | PASS | orchestration module in mg_core, no Qt (configure-time link check, governance.qt_free_core) |
| V Test-first | PASS | planted cases written before the matcher; planted manifest mismatch |
| VI Honest quality | PASS | disagreements listed, not hidden; first-run report kept; support is not musical judgement |
| VII Provenance | PASS | set read only through its manifest hashes; labels from the separate generator |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/orchestration/critique_check_match.h   (new)
src/orchestration/critique_check_match.cpp                  (new; added to mg_core sources)
tests/r6/critique/matcher/matcher_check.cpp                 (new)
tests/r6/critique/matcher/validation-report.json            (first scored run, written once with --write)
tests/r6/critique/matcher/README.md                         (new)
tests/core/CMakeLists.txt                                   (core.r6_critique_match)
tests/fixtures/pins-manifest.json                           (class of the new report)
.gitattributes                                              (report eol=lf)
```

## Design decisions

- D1 Labelling order (FR-003): `not_checkable` from the splitter (its reason kept) -> metric not a registry id or
  alias -> `unsupported/unknown_metric` -> no fact of the needed kind -> `unsupported/no_fact` -> locator differs ->
  `contradicted/locator` -> direction differs -> `contradicted/direction` -> |stated - measured| > precision + 1e-9 ->
  `contradicted/number` -> `supported`. Known metric with no number, locator or direction -> `not_checkable/no_claim`.
- D2 Fact choice: a located statement uses the located fact of the metric; a direction statement (above/below) uses
  the direction fact; a plain number uses the metric fact. Located statements with a number compare the number with
  the located fact's value.
- D3 Locator comparison: section names compare after normalisation (upper case, ordinal names already normalised by
  the splitter); a bar span matches when it lies within the start and end bars of the fact's section.
- D4 rises/falls: the facts carry only above/below, so a statement whose only claim is rises or falls has no fact of
  its kind -> `unsupported/no_fact` (never supported).
- D5 Advice with an expected value: compared as a number against the post-change fact of the metric when supplied,
  else `not_checkable/prediction_without_post_facts`.
- D6 Validation run: statements are split by `splitCritique` from their text (not read from the construction
  fields), so the test measures splitter plus matcher end to end; the construction label is read only to score.
- D7 First-run report: per-label agreement, confusion table, disagreement list (id, construction label, matcher label,
  reason), set hash. Written into the build tree on every run and compared byte for byte with the committed copy;
  `--write` writes the committed copy and refuses when it already exists (no tuning after the first scored run).

## Known issues

- Analyze HIGH H1 (fixed in FR-005): the hard SC-001 failure and the no-tuning freeze could conflict on the first
  scored run; the spec now says the first run counts after the planted cases pass, its report is kept, and a SC-001
  failure fails the feature and goes to a new MG id rather than tuning.
- Analyze MEDIUM M1: implement is blocked until MG-701 (slot-8) and this branch's MG-723 implement land; T001 gates it.
- Analyze MEDIUM M2: alias recognition (FR-004) lives in the MG-723 splitter; the matcher treats an unrecognised
  phrase as `unknown_metric`, so an alias gap in MG-723 surfaces here as unsupported (conservative, never supported).
- Analyze LOW L1: FR-007 is a constraint with no own task; covered by the Qt-free guard and the absence of network
  code (T005).
- Analyze LOW L2: SC-005 timing (< 1 s) is measured in T007; 600 statements take milliseconds, so load is not a risk.
- Coverage: FR-001..008 and SC-001..005 each map to at least one of T003..T011 (100%).

## Complexity Tracking

None.
