# Implementation Plan: Manuscript drift check

**Branch**: `feat/mg-800-824-paper-pipeline` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

## Summary

A `drift-check` subcommand in scripts/experiments/evidence.py reads the manuscript (read only) and a tables folder
rendered by MG-821 `tables`, compares every marked table region and inline number with the rendered fragment, flags
numerals typed by hand inside marked results sections and reports marker coverage. Tests in tests/r6/paper/drift/ build
fixture manuscripts at test time from a read-only copy of docs/lab/paper/manuscript.md plus committed synthetic
fragments (tests/r6/paper/drift/fixtures/tables/, rendered by MG-821 from its synthetic scenario), run the clean,
planted (former E27: 8 x 40 edits, 4 x 40 benign) and unmarked cases, and compare the planted study's report with
report-golden.json.

## Technical Context

**Language/Version**: Python 3 standard library (`re`, `json`, `random` for seeded positions in the test), `python -I`
**Primary Dependencies**: evidence.py (`Fail`, exit codes, `dumps`); MG-821 fragment and numbers format
**Storage**: none written by the check; tests write only to a temporary folder
**Testing**: governance.r6_drift_clean, governance.r6_drift_planted, governance.r6_drift_unmarked (one file
`tests/r6/paper/drift/test_drift.py <case>`, registered in tests/r6/experiments.cmake)
**Target Platform**: Windows x64
**Project Type**: script tooling for the evidence pack
**Performance Goals**: the 480-manuscript planted study under 60 s (in-process calls of the checker)
**Constraints**: offline; docs/lab/paper/ read only; no C++ change
**Scale/Scope**: about 120 lines in evidence.py, one test file, three fixture fragments, one golden report

## Constitution Check

- Qt-free core untouched, no C++: PASS. Python only in scripts/experiments and tests: PASS. Offline, 0 USD: PASS.
  docs/lab/paper/ read only (the fixture is a copy in a temporary folder): PASS. No fabricated evidence (synthetic
  fragments, labelled): PASS.

## Design

1. `drift_fragments(tables)`: `{id: LF text}` of every `<id>.md` except numbers.md and `{E-NN/field: value}` parsed from
   numbers.md lines `- E-NN/<field>: <!-- r6:num E-NN/<field> -->value`.
2. `drift_check(text, fragments, numbers)`: one pass over LF lines with trailing spaces removed:
   - a line `<!-- r6:table <id> ...-->` opens a region (unknown id -> Fail exit 3); lines to `<!-- /r6:table <id> -->`
     are compared with the fragment's lines; first differing line -> item {kind table, line, marker, manuscript,
     rendered}; no closing marker -> {kind unclosed, line of the opener}; a different line count -> the first line
     past the shorter one.
   - every `<!-- r6:num (id) -->(token)` in other lines (token regex: `\[[^\]]*\]|< 0\.001|-?\d+(?:\.\d+)?|[A-Za-z_]+|-`;
     unknown id -> exit 3) compared with the rendered value -> item {kind number}.
   - `<!-- r6:results-section -->` opens, `<!-- /r6:results-section -->` or a heading line closes a results section;
     inside, numerals (`(?<![\w.])-?\d+(?:\.\d+)?`) in the line after removing HTML comments and inline-number tokens
     are `unmarked` items; marked numerals (inside table regions within results sections plus inline values) count
     toward coverage.
3. Outcome `drift` if any item else `clean`; warning `no r6 marker in the manuscript` when no marker was seen.
4. `drift_main(args)`: `--manuscript` (default docs/lab/paper/manuscript.md), `--tables` (default
   evidence-release/tables/); missing file or folder -> exit 3; prints the report JSON
   (`midigenesis.r6.drift_check.v1`).

## Test design (former E27)

- Fixture: the real manuscript text with, right after the `## 5. Results` heading, a marked results section holding
  prose without numerals, the two fixture fragments and sentences with inline numbers for every id of numbers.md.
- Edit classes (seeded `random.Random(20261203 + class index)`, 40 positions each, one edit per manuscript): digit
  change, extra decimal digit, interval bound change, sign flip, outcome word change, adjacent row swap, n change,
  hand-typed sentence with a numeral in the results section. Expected: an item at the edited line with the region's
  marker (unmarked: no marker).
- Benign classes: trailing whitespace or a blank line outside regions, prose line split (reflow), a sentence without
  numerals inserted outside regions, a second identical copy of a fragment pasted between paragraphs. Expected:
  outcome clean.
- report-golden.json: per class planted, detected, misplaced, and per benign class alarms; compared byte for byte.

## Project Structure

```text
scripts/experiments/evidence.py                        drift-check subcommand (MG-824)
tests/r6/paper/drift/test_drift.py                     clean, planted, unmarked
tests/r6/paper/drift/fixtures/tables/*.md              synthetic fragments and numbers (MG-821 renderer)
tests/r6/paper/drift/report-golden.json                planted study report
tests/r6/experiments.cmake                             registration
```
