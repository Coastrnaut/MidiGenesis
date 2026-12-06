# Implementation Plan: Formatter idempotence and parse-format round-trip property suite

**Branch**: `feat/mg-682-735-mgl-quality` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/734-mg-734-formatter-idempotence-and-parse-format-round-tri/spec.md` (MG-734, R6-168)

## Summary

A Qt-free mg_core MGL module (`roundtrip_check`) checks five properties of the canonical formatter on any loaded
document: P1 idempotence, P2 parse-format-parse AST equality, P3 equal SMF sha256 after compile, P4 text -> JSON -> text,
P5 transaction patch commutes with formatting. Failures are shrunk by greedy delta debugging over the document's JSON
(array elements = statements and list items, object members = block items) to a 1-minimal document and returned as
counterexamples. Two C++ tests run it on the 24 R6-004 songs, the `mgl examples` plans and 5,000 MG-726 valid
sentences, and on a planted formatter bug (dropped REGISTER) injected through a test-only formatter hook.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64)

**Primary Dependencies**: mg_core mgl: parser (parseText), ast_json (toJson, fromJson, sameAst), format (formatText), compiler (compile), transaction (Project, revisionOf, applyTransaction), editor (loadPlanSource), examples (modelExamples), grammar_fuzz (MG-726 valid sentences); midi/smf (compositionToSmf, writeSmf); core sha256

**Storage**: none in the library; the shrink test compares the committed sample counterexample and rewrites it only with `--write`

**Testing**: CTest `core.r6_mgl_roundtrip_properties`, `core.r6_mgl_roundtrip_shrink` (mg_core_tests, every preset)

**Target Platform**: Windows x64

**Project Type**: library + test tools

**Performance Goals**: the properties test (about 5,100 documents, two compiles each for P3 and P5) under 900 s in Release

**Constraints**: Qt-free, offline (0 USD), deterministic, single-threaded; no product behaviour change

**Scale/Scope**: 24 songs, the model examples, 5,000 generated sentences; 5 properties

## Constitution Check

- I toolchain PASS; II offline deterministic core (no I/O, no threads) PASS; III engines untouched PASS; IV MIDI
  correctness: P3 compares exported SMF bytes PASS; V test-first: two named tests registered first PASS; VI honest
  claims: checked/held/failed/skipped are counted, skips carry reasons PASS; VII provenance/MIT: generated and committed
  fixture text only PASS. Post-design re-check: PASS.

## Design

Contract: [contracts/roundtrip-check.md](contracts/roundtrip-check.md). Data model: [data-model.md](data-model.md).

- `include/midigenesis/mgl/roundtrip_check.h`, `src/mgl/roundtrip_check.cpp` (mg_core).
- `RoundtripOptions`: seed (compile seed 1 and the MG-726 seed 20261203), note limit 20,000, `formatter` (a
  `std::function<FormatResult(const Document&)>`, default `formatText`; the planted test replaces it), `shrink` on/off.
- `checkDocument(text, set, options)`: load with `loadPlanSource`; not loaded -> `invalid` (no property scored). Let
  `d = parse(x)`, `f = formatter(d)`:
  - P1: `formatter(parse(f)) == f` byte for byte.
  - P2: `sameAst(parse(f), d)` (canonical AST JSON, no locations).
  - P3: compile `d` and `parse(f)` with seed 1 and the note limit; both refused -> skipped (`compile_refused`); else
    sha256 of `writeSmf(compositionToSmf(c))` equal.
  - P4: `formatter(fromJson(toJson(d))) == f`.
  - P5: no track -> skipped (`no_track`); compile refused -> skipped; else build `Project{d, compile(d)}` and
    `Project{parse(f), compile(parse(f))}`, apply `Transaction{revisionOf(p), {adjust_track first track, program 5}}`;
    compare `formatter(plan)` after apply (both refused with the same codes counts as held).
  - A formatter refusal or a parse failure of `f` fails P1 (and P2/P4) with that reason.
- Shrinking (`shrinkCounterexample`): canonical JSON of `d`; candidates in a fixed order (depth-first over the JSON;
  for each array element and each object member except `mgl_version` and required `name` fields, the document without
  it); a candidate is kept when `fromJson` loads it and the same property still fails; repeat until a full pass removes
  nothing (1-minimal). The result keeps property, seed, input sha256, statement counts before and after and the text.
- Report (`RoundtripReport::json()`, `midigenesis.mgl.roundtrip.v1`): per input set and property checked, held,
  failed, skipped (reason counts), invalid inputs, counterexamples; deterministic.
- Tests (tests/r6/mgl/roundtrip/): `properties_check.cpp` (all three input sets, 0 failures, counts, determinism of
  the report over the songs and examples, a non-loading input counted invalid); `shrink_check.cpp` (planted dropped
  REGISTER formatter over the songs: P2 fails, shrunk document has exactly one track with a register and is 1-minimal,
  re-check still fails, no counterexample without the plant; the sample under
  `tests/r6/mgl/roundtrip/counterexamples/planted-dropped-register.json` equals the generated one, `--write`
  regenerates).

## Assumptions

- "Patch" in P5 is the MGL transaction patch; the fixed patch is `adjust_track` program 5 on the first track (a
  deterministic, always-applicable edit).
- 5,000 generated sentences: `runGrammarFuzz` valid mode with `maxCases = 5000`, a large k and no stability or invalid
  runs; the MG-726 per-case checks are not repeated here.
- Comments are dropped by the canonical form; inputs are compared after parsing, so comments never count as a failure.
- The planted bug is a test-side formatter (clears REGISTER on every track, then calls `formatText`); product code is
  unchanged.

## Known issues

- Product finding (implement, 2026-12-06): 7 of the 5,000 generated sentences fail P1, P2 and P4 (21 recorded
  counterexamples, each shrunk to one track with one IN-section override): the parser accepts a keyword (BEAT, BPM,
  LENGTH) as an override theme name and the formatter refuses it with `mgl.fmt.unrepresentable`. Per the clarification
  the fix is a separate scoped bug (suggested new MG id: make the formatter print, or the parser refuse, keyword theme
  names in overrides); the failures are recorded in `tests/r6/mgl/roundtrip/counterexamples/recorded-product.json`
  (`--write` regenerates; an entry that no longer fails is reported stale, so the fix must remove it).

- /speckit-analyze (2026-12-05): 0 critical, 0 high; 3 low fixed in tasks.md (entity name PropertyCount as in
  data-model.md; counterexample JSON fallback text; counterexample sort order). Coverage: FR-001..FR-008 and SC-001..SC-004
  each map to at least one task (FR-001/2/3/4 T003-T004, FR-005 T007, FR-006 T005, FR-007 T006, FR-008 T010-T011).
