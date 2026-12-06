# Implementation Plan: Frozen critique statement generator for checker validation

**Branch**: `feat/mg-701-amend1206` (group branch) | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/701-mg-701-frozen-critique-statement-generator-for-checker/spec.md`

## Summary

Add a `critique` area to `scripts/experiments/validity.py` (standard library, `python -I`):

1. `critique capture --bin DIR` (authoring, run once): for each of the 24 R6-004 songs runs
   `midigenesis_ws studio analyze --all --mgl <song> --json` (falls back to `midigenesis_studio_core` when the Qt
   binary is absent) and writes `tests/r6/critique/validation_set/facts.json`: per song the fixture sha256, the
   section spans from the song's R6-004 sidecar (the section plan the song realises), every known registry metric
   (id, family, value, units, explanation), located facts parsed from the five `song.*` explanations that name a
   section, and derived direction facts (each metric against the median of the 24 songs). The binary's
   `--version --json` provenance is stored in the file header.
2. `critique write` (authoring and regeneration): reads only `facts.json` and
   `scripts/experiments/critique_templates.json`, draws with RandomStream (seed 20261203) and writes
   `statements.jsonl` (600 records, sorted keys, LF), `README.md` and `manifest.json`.
3. `critique check [--self-test]` and `critique test` (CTest `governance.r6_critique_validation_set`): regeneration
   identity, counts, label-to-class agreement, fact existence and precision agreement, form coverage, manifest hashes,
   the import rule, the frozen-before-checker rule, and planted defects.

## Technical Context

**Language/Version**: Python 3 standard library (`python -I`), in the experiment pipeline folder (owner rule 2026-12-05)
**Primary Dependencies**: `scripts/experiments/stats.py` RandomStream (already imported by validity.py)
**Storage**: committed JSON, JSONL and Markdown under tests/r6/critique/validation_set/
**Testing**: CTest `governance.r6_critique_validation_set` (one test; prints `r6_critique_validation_set: OK`)
**Target Platform**: any (Windows CI); LF bytes, sorted keys
**Project Type**: experiment fixture generator plus check
**Performance Goals**: check under 30 s
**Constraints**: offline, no model, no build needed to regenerate, no import from or path into checker code
**Scale/Scope**: 24 songs, about 118 registry metrics each, 600 statements

## Constitution Check

- Qt-free core untouched: no src/ change; only a CMake test registration. PASS
- Python only in scripts/experiments, `python -I`, added to the existing validity.py plus one data file. PASS
- Offline, 0 USD, no provider, no model; the capture step runs only the local studio binary. PASS
- No copied music or text: facts are measurements of the project's own R6-004 songs; templates written here. PASS
- Separation of authors: this feature writes no checker code; the checker paths are excluded by a scanned rule. PASS

Post-design re-check: unchanged, PASS.

## Project Structure

```text
specs/701-mg-701-frozen-critique-statement-generator-for-checker/  plan, research, data-model, quickstart, contracts/, checklists/
scripts/experiments/validity.py              # + critique area (capture, write, check, test)
scripts/experiments/critique_templates.json  # frozen template list (classes, forms, patterns, aliases, invented names)
scripts/experiments/README.md                # one line for the new area
tests/r6/critique/validation_set/facts.json      # captured measured facts (24 songs)
tests/r6/critique/validation_set/statements.jsonl # 600 labelled statements
tests/r6/critique/validation_set/manifest.json   # sha256 + size of facts, templates, statements, README; set hash
tests/r6/critique/validation_set/README.md       # classes, counts, loading rule, limits
tests/governance/CMakeLists.txt              # + governance.r6_critique_validation_set
```

**Structure Decision**: one area in the existing validity.py (owner: few Python files); data under tests/r6/critique/.

## Design

### Classes, labels and counts (FR-002, clarification 5)

| Class | Label | Count | Built from |
|---|---|---|---|
| `true_precision` | supported | 200 | a metric fact (150) or a located fact (50), number stated at its precision |
| `altered_number` | contradicted | 50 | a metric fact, number moved outside its stated precision |
| `wrong_bar` | contradicted | 50 | a located fact stated at another section or bar span of the same song |
| `wrong_direction` | contradicted | 50 | a direction fact stated with the opposite direction |
| `invented_metric` | unsupported | 50 | a section fact of the song (its source_fact); a metric name from the invented list (not an id, not an alias) |
| `taste_advice` | not_checkable | 200 | a section fact of the song; taste or advice wording |

### Precision rule

Stated precision is the half-width of the rounding the statement uses: 2 decimals -> 0.005, 3 decimals -> 0.0005,
whole percent -> 0.005 (as a fraction), one-decimal percent -> 0.0005. A supported number satisfies
`abs(stated - value) <= precision`. An altered number satisfies `abs(stated - value) >= max(0.1, 0.25*abs(value))`
(and stays in the metric's [0,1] range when the value is a normalized 0..1 metric; otherwise moved upward).

### Surface-form families (FR-005)

`order` (fact first / locator or song first), `number` (2 or 3 decimals / percent), `alias` (metric id / plain alias
from the template file), `locator` (section name / bar span "bars a-b" / ordinal "the second chorus"), `hedge`
("about", "roughly", "it looks like"). Each template lists its family tags; every class uses at least three families
and no template yields more than 25% of its class (draw rotates templates round-robin over a seeded order).

### Facts

- Metric facts: `F-<song>-M-<metric id>`; only metrics with a known numeric value.
- Located facts: `F-<song>-L-<metric id>`; parsed from `song.energy_curve_fit` ("largest X at S"),
  `song.hook_distinctiveness` ("(S)"), `song.hook_recurrence` ("lowest X in S"), `song.melody_fit_section_min`
  ("weakest section S: ... X") and `song.section_contrast` ("largest X at A -> B", locator is B); the section span
  comes from the sidecar plan.
- Section facts: `F-<song>-S-<section>`: name, start bar, end bar (1-based, inclusive).
- Direction facts: `F-<song>-D-<metric id>`: `above` or `below` the median of the 24 songs' values (metrics equal to
  the median are skipped).

### Import and freeze rules (FR-007, US2)

- Checker paths (frozen list in critique_templates.json): `src/orchestration/critique_check`,
  `include/midigenesis/orchestration/critique_check`, `tests/r6/critique/splitter`, `tests/r6/critique/matcher`.
  The check parses validity.py's `import`/`from` statements with `ast` and scans its string literals; any hit fails.
- Frozen before the checker: when any checker path exists in the repository, the last commit that changed a file
  listed in the manifest must be an ancestor of the first commit that added a checker path (`git log`,
  `git merge-base --is-ancestor`); when git history is unavailable (shallow clone) the check says so and keeps the
  hash checks.

### Loading rule for checker features

Read `manifest.json`, recompute sha256 of each listed file, refuse on any mismatch, then read `statements.jsonl`
and `facts.json`. Documented in the README and in contracts/validation-set.md.

## Assumptions

- Section spans come from the R6-004 sidecar plans, which the songs realise bar for bar (fixture README); the
  `song.section_contrast` explanation's "N bars measured" is cross-checked against the plan's total length at capture.
- The capture step uses the slot's Release `midigenesis_ws` with the default realisation (no seed list), recorded
  with its `--version --json`; regeneration never runs it again (frozen facts).
- E48 counts "contradicted or unsupported" together for its primary recall; the per-class labels stay distinct.
- Invented metric names are checked against every registry id in facts.json and every alias in the template file.
- The CTest calls `python -I scripts/experiments/validity.py critique test` (self-test of planted defects, then the
  repository check).

## Known issues

- Template statements are cleaner than free prose (README limit; E48 also measures splitter recall on real text).
- The facts are tied to the capture build; a later metric change does not change the frozen set (by design).
- Analyze round 1 (2026-12-06): 0 CRITICAL, 0 HIGH; U1 (invented-metric source fact) fixed; U2 (LOW, clamping wording) kept as is.

## Complexity Tracking

None.
