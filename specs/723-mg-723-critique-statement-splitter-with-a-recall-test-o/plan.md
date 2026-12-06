# Implementation Plan: Critique statement splitter with a recall test on real stored text

**Branch**: `feat/mg-721-741-stats-critique` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: specs/723-mg-723-critique-statement-splitter-with-a-recall-test-o/spec.md (MG-723, R6-158)

## Summary

A deterministic, rule-based splitter in mg_core (`include/midigenesis/orchestration/critique_check.h`,
`src/orchestration/critique_check.cpp`, namespace `mg::orch`): `splitCritique(text, options)` returns
`CritiqueStatement` records (text, byte span, number and precision, metric id or unrecognised phrase, locator,
direction, hedge, fact ids, checkable and reason) and `critiqueStatementsJson(...)` serialises them canonically
(sorted keys, fixed number formatting) for byte-identity. Metric recognition uses the registry ids
(`metricRegistry()`) plus a frozen alias table (`critiqueMetricAliases()`, a copy of the MG-701 template list's
36 aliases, checked equal to that file by the test). Two Qt-free test programs under `tests/r6/critique/splitter/`
registered in tests/core/CMakeLists.txt: `r6_critique_splitter_check` (validation set through its manifest,
per-statement parts, per-song paragraphs, byte identity, planted manifest mismatch) and
`r6_critique_splitter_real_recall_check` (MG-672 stored subset: hashes, cited-fact references, recall report
`tests/r6/critique/splitter/real-text-recall.json`; named skip when local sources are absent).

## Technical Context

**Language/Version**: C++20 (MSVC), CMake presets
**Primary Dependencies**: mg_core (core/json.h, core/project.h sha256Hex, analysis/metric_registry.h)
**Storage**: reads tests/r6/critique/validation_set/ (MG-701), tests/r6/critique/stored/manifest.json (MG-672) and the
recorded MG-642 stage files named there; writes tests/r6/critique/splitter/real-text-recall.json
**Testing**: core.r6_critique_splitter, core.r6_critique_splitter_real_recall (mg_core_tests programs)
**Target Platform**: Windows x64
**Project Type**: core library + tests
**Performance Goals**: 600 statements split in well under 1 s
**Constraints**: Qt-free, no network, no randomness; English rule lists
**Scale/Scope**: ~600 lines splitter, two test programs of ~300 lines

## Constitution Check

| Principle | Status | How |
|-----------|--------|-----|
| I Native Windows toolchain | PASS | MSVC + CMake, mg_core only |
| II Offline deterministic | PASS | no network; pure function of the text; canonical JSON |
| III Modular | PASS | orchestration module in mg_core; no Qt (configure-time link check, governance.qt_free_core) |
| V Test-first | PASS | checks written before the splitter; planted manifest mismatch |
| VI Honest quality | PASS | splitter labels no support; real recall with n, skip named, small n stated |
| VII Provenance | PASS | set read through its manifest; stored items through both hashes; model and date labels kept |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/orchestration/critique_check.h        (new)
src/orchestration/critique_check.cpp                       (new; added to mg_core sources)
tests/r6/critique/splitter/splitter_check.cpp              (new)
tests/r6/critique/splitter/real_recall_check.cpp           (new)
tests/r6/critique/splitter/real-text-recall.json           (written by the real-recall check where sources exist)
tests/r6/critique/splitter/README.md                       (new)
tests/core/CMakeLists.txt                                  (two tests)
tests/fixtures/pins-manifest.json                          (class of the new files)
```

## Design decisions

- D1 Sentence cut: terminators `.`, `!`, `?`, `;` and newlines, except inside numbers (`0.62`), after known
  abbreviations (`e.g.`, `i.e.`, `vs.`, `approx.`), inside ids (`song.melody_fit`), and before a lower-case
  continuation. Clause cut: `, and`, ` and `, `;` only when both sides carry their own claim (number, metric or
  direction).
- D2 Numbers: decimal or percent tokens not part of an id, song name (`main-13`), bar span or section name;
  percent -> fraction; precision = 0.5 x 10^-(decimals), divided by 100 for percents.
- D3 Metric: the longest registry id or alias found in the statement (case-insensitive for aliases); otherwise an
  unrecognised phrase from the patterns "the X of", "X is", "on X", "X in" (recorded, matched to nothing).
- D4 Locator: `bar N`, `bars N-M`, section tokens (upper-case names with optional `_N`), ordinals ("the second
  refrain" -> REFRAIN_2), "the coda"/"the intro"/"the outro"; track names after "track"; note ids `n<digits>`.
- D5 Direction: above/below (too high, above the median, higher than), rises/falls (rises, climbs, drops, falls).
- D6 Not checkable: taste words (feels, sounds, love, heartfelt, polite, exciting), advice (try, consider, could,
  would, should, add), listening (hear, listen, sounds like) without a number and without a metric; reason names the
  first matched list; `language` when more than 30% of letters are outside ASCII.
- D7 Fact ids: `F\d+` tokens and `(F3, F4)` lists.
- D8 Test-side comparison of locators: a bar span is compared with the facts.json section span of the stated
  section; ordinals and names normalise to section ids.

## Known issues

- Analyze HIGH U1 (fixed): the real-recall check writes its report into the build tree; the committed copy only with
  `--write`, so a gate run leaves the source tree clean.
- Analyze MEDIUM A1: the recorded MG-642 stage files (.autonomy/evidence/MG-642/real-song/stages/S5a.json, S5b.json)
  are local evidence that is not present on this machine and was never committed; until the owner restores them the
  real-recall check prints its named skip and no measured recall exists.
- Analyze LOW I1: "byte span" in the spec is `begin`/`end` in the data model.
- Implement deviation D1: the "lower-case continuation" exception is not applied; statements such as "main-05 reaches
  ..." start in lower case, so a sentence ends at . ! ? followed by white space unless the period closes a known
  abbreviation. A bare ", " cuts a clause only when both sides are complete claims (metric plus its own number,
  direction or locator), so "X sits at about, 39% for S" stays one statement (converge T012).
- Implement deviation D5: "falls/drops in <locator>" is a location, not a direction (as the MG-701 records state it);
  "the median is above <song>" inverts to below.
- Converge T013: the real-recall item hash uses a Python-compatible canonical writer (json.dumps sort_keys, compact
  separators, ensure_ascii=False, Python float repr) with known answers checked on every run.

## Complexity Tracking

None.
