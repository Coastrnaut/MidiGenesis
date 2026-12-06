# Implementation Plan: Relation declarations for every registered metric

**Branch**: `feat/mg-705-730-metric-verification` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/712-mg-712-relation-declarations-for-every-registered-metri/spec.md` (MG-712, R6-138)

## Summary

Extend the one per-metric validity record of MG-646 (`MetricCard` in `include/midigenesis/analysis/metric_registry.h`)
with a relation-expectation field (`relations`, one `MetricRelation` per declared relation) and fill it from one data
translation unit, `src/analysis/metric_relations_data.cpp`: one row per metric with one column per declared relation
(nine columns), each cell a kind code plus a reason key; reasons are one-line statements derived from the metric's
formula, units and scope. The registry build attaches the expanded declarations to every card. A validation function
reports every defect of a declaration table (unknown id, unknown relation, unknown kind, missing map/direction/reason,
duplicate or missing pair). A canonical text form gives one sha256; the generated table document
`docs/lab/engineering/rounds/round6/metric-relations.md` shows the hash, counts and every row. The CTest program
`core.r6_metric_relation_declarations` checks completeness, planted defects, the MG-287 rows and the committed document
(its `--write` mode regenerates the document; C++ only, owner rule 2026-12-04, no Python tooling).

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64), CMake presets

**Primary Dependencies**: mg_core only (analysis registry, core sha256/json). No Qt, no network.

**Storage**: N/A (compiled table); committed generated document under docs/lab/engineering/rounds/round6/

**Testing**: CTest `core.r6_metric_relation_declarations` via `mg_test_program(mg_core_tests ...)` in `tests/core/CMakeLists.txt`, source `tests/r6/metamorphic/relation_declarations_check.cpp`

**Target Platform**: Windows x64 (Release; Qt-free core preset built by the gate)

**Project Type**: library data in mg_core (analysis)

**Performance Goals**: table expansion once at registry build (118 x 9 rows); negligible

**Constraints**: Qt-free; offline; deterministic canonical text (LF, fixed order); no metric value computed by this feature

**Scale/Scope**: 118 registered metrics x 9 declared relations = 1,062 declarations

## Constitution Check

| Principle | Status | How |
|-----------|--------|-----|
| I Native Windows toolchain | PASS | C++20/MSVC/CMake; no new dependency |
| II Offline deterministic core | PASS | pure data in mg_core analysis, no Qt/network include |
| III Modular engines | PASS | additive field on the existing registry record; no new module boundary |
| IV Verified MIDI correctness | PASS | no MIDI path touched |
| V Test-first | PASS | the named test is written first and fails to compile/link without the field and data |
| VI Honest quality | PASS | declarations are prior expectations, not results; `undeclared` counted, not guessed |
| VII Provenance/privacy | PASS | reasons cite the registry formula and MG-287; no external data |

Post-design re-check: PASS; Complexity Tracking empty.

## Design

### Declared relation set (nine keys, fixed order)

`transpose`, `tempo_scale`, `time_shift:bars`, `time_shift:ticks`, `track_reorder`, `channel_remap`,
`enharmonic_respell`, `section_reorder` (the MG-707 catalogue with time_shift split by its two expectation-set
variants) and `velocity_scale` (MG-287's velocity perturbation, x0.82 at its tested step; not an MG-707 relation).

### Data shapes (metric_registry.h)

```text
struct MetricRelation { relation, kind ("invariant"|"equivariant"|"known-change"|"undeclared"), map (equivariant map
                        or known-change direction), tolerance (absolute, invariant only; default 1e-9), reason }
MetricCard::relations   // one per declared relation, relation order
metricRelationKeys()    // the nine keys
struct MetricRelationRow { id, relation, kind, map, tolerance, reason }   // flat form for validation
metricRelationRows()    // every declaration, registry then relation order
validateMetricRelationRows(rows) -> vector<string>  // one message per defect, empty = valid
metricRelationsCanonical(rows) -> string; metricRelationsSha256() -> hex
metricRelationsMarkdown() -> the committed document text
```

### Data file (metric_relations_data.cpp)

A table `{id, "c c c c c c c c c"}` with one code per relation column: `I` invariant (reason key), `E` equivariant
(map), `K` known-change (direction), `U` undeclared (doubt); each cell is `CODE:reasonkey`. A reason dictionary maps
keys to one-line reasons (e.g. `iv` = "reads only intervals between pitches; transposition adds k to every pitch").
Per-cell maps, directions and tolerances come from the reason entry. Expansion produces `MetricRelationRow`s; a missing
table row for a registry id or an unknown reason key yields a validation message (never a silent default).

### Declaration principles (from formula, units and scope)

- `enharmonic_respell`: invariant for all (the score of record stores MIDI numbers; MG-707: identity on the score).
- `channel_remap`: invariant for all (channel 10 fixed; metrics and the preview render read channel only to detect drums).
- `transpose`: invariant for interval, key- and chord-relative, pitch-class histogram entropy, register-difference and
  timing metrics; octave-band metrics (`pitch.register_shift_jsd`, `texture.register_occupancy`) undeclared (band edges
  move); audio known-change for spectral centroid (rises for k > 0), undeclared for the rest.
- `tempo_scale`: invariant for tick-based metrics; `groove.timing_deviation` equivariant `x 1/f` (milliseconds);
  `expressive.tempo_deviation` invariant within 1e-4 (integer microsecond rounding); audio undeclared, transient
  density known-change.
- `time_shift:bars`: invariant for bar-relative and onset-set metrics; metrics iterating bars or beats from bar 0
  (density consistency, empty beats, density arc, polyphony samples, form matrices, complementary coverage, groove
  consistency) known-change or undeclared with the reason; four-bar phase metrics undeclared unless the shift is a
  multiple of four.
- `time_shift:ticks`: invariant for pitch-only and interval metrics; metre-position metrics known-change (meter
  coherence falls) or undeclared.
- `track_reorder`: invariant except order-dependent pair rules (`groove.timing_deviation` undeclared) and audio mixing
  order (invariant within 1e-6).
- `section_reorder`: pooled histogram metrics invariant for engine-free songs; order-dependent metrics undeclared.
- `velocity_scale`: invariant for metrics that read no velocity; MG-287 studied metrics exactly as MG-287 tested
  (invariant 1e-9; `rhythm.accent_alignment` 0.05); velocity correlations invariant within 0.02 (integer rounding);
  velocity ranges known-change (falls); audio level known-change (falls).

### Generated document

`docs/lab/engineering/rounds/round6/metric-relations.md`: header (schema `midigenesis.r6.metric_relations.v1`, table
sha256, regeneration command), counts per kind and per relation x kind, then one table row per metric with the nine
cells (`kind[ map]`), then the reason dictionary. Regenerate: `mg_core_tests r6_metric_relation_declarations_check
--write <repo>`.

### Tests (core.r6_metric_relation_declarations)

1. count = registry size x 9; every pair once; all kinds in the allowed set; validation of the built rows is empty.
2. planted defects: unknown id, unknown relation, unknown kind, equivariant without map, known-change without
   direction, empty reason, duplicate pair, missing pair: each yields one message naming the row.
3. MG-287 rows: every id of `validity::studiedMetrics()` has `tempo_scale` invariant (1e-9) and `velocity_scale`
   invariant with MG-287's tolerance, reason citing MG-287.
4. every card's `relations` equals the rows of its id.
5. committed document equals `metricRelationsMarkdown()` (CRLF tolerant); hash changes when one reason changes.

Evidence: `.autonomy/evidence/MG-712/` holds the count-check and named-test logs (command, exit code, log sha256,
revision); repository-relative paths only.

## Project Structure

```text
include/midigenesis/analysis/metric_registry.h        # MetricRelation, MetricCard::relations, API
src/analysis/metric_relations_data.cpp                # data table + expansion, validation, canonical text, markdown
src/analysis/metric_registry.cpp                      # attach relations to cards at registry build
tests/r6/metamorphic/relation_declarations_check.cpp  # named test
tests/core/CMakeLists.txt                             # registration
docs/lab/engineering/rounds/round6/metric-relations.md # generated, committed
```

`src/analysis` sources are globbed or listed in src/CMakeLists.txt; the data file is added there if listed.

## Assumptions

- The MG-707 catalogue as merged is the relation source; a catalogue change needs new declarations and a new hash.
- Declarations are on the raw value in the metric's units (normalised values clamp).
- `section_reorder` claims hold only for engine-free songs, the relation's applicable domain (MG-707 contract).
- The E41 entry freezes the table sha256; this feature provides the hash and the stale-document check only.
- registryJson (docs/metrics/metric-registry.json) is not extended (no churn of the pinned registry export); the card
  command of MG-730 shows the relations.

## Known issues

- Declarations are prior claims by the feature agent; they are tested by E41/MG-711, not here.
- Analyze round 1 (0 CRITICAL/HIGH): F1 LOW the test covers the whole MG-287 studied set (8 ids), a superset of the
  "at least 5" of the acceptance; U1 LOW an `undeclared` reason is checked as non-empty (its content is reviewed, not
  machine-checked); C1 LOW core-release build/tests run in the lead's gate (owner rule B6), not in the slot.
