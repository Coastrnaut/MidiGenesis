# Implementation Plan: Diagnostic code registry and diagnostic-quality census

**Branch**: `feat/mg-682-735-mgl-quality` | **Date**: 2026-12-05 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/735-mg-735-diagnostic-code-registry-and-diagnostic-quality/spec.md` (MG-735, R6-169)

## Summary

A Qt-free mg_core MGL module (`diagnostic_registry`) holds one static table of every MGL diagnostic code (code, stage,
severity, hint flag, production or rule, message template) and a static seed table (per code: input kind, template with
a marked offending span, values for at least 25 deterministic variants, or an `unreachable` note with a reason). A census
runs every seed variant plus the MG-726 (R6-167) invalid-mode cases through the matching MGL stage pipeline and scores
each produced diagnostic of the seeded code on Q1..Q4 with Wilson 95% intervals, per code and per stage, errors apart
from warnings and notes. The registry JSON (`docs/mgl/grammar/diagnostics.json`) and the census table
(`docs/lab/engineering/rounds/round6/mgl-diagnostic-quality.md`) are generated in process; C++ test programs scan the
MGL sources, check the registry, check the census and compare the committed files.

## Technical Context

**Language/Version**: C++20 (MSVC, Windows x64)

**Primary Dependencies**: mg_core mgl: diagnostic, editor (loadPlanSource), preview (previewCompile), lint (lintPlan), compiler (compile), schema (validateJsonSchema, mglJsonSchema), format (formatSource, migrateJson), transaction (loadTransactionJson), decompiler (decompileMidi), grammar_export (production table: codes and follow lists), grammar_fuzz (MG-726 invalid mode); core/json

**Storage**: none in the library; the test programs read `src/mgl/*` and the committed files under ROOT and write the two generated files only with `--write`

**Testing**: CTest `core.r6_mgl_diag_registry`, `core.r6_mgl_diag_quality`, `governance.r6_mgl_diag_registry_fresh` (mg_core_tests, every preset)

**Target Platform**: Windows x64

**Project Type**: library + test tools

**Performance Goals**: census (about 200 codes x 25 variants plus the MG-726 invalid cases) well under 300 s in Release

**Constraints**: Qt-free, offline (0 USD, zero outbound connections), deterministic, single-threaded; no diagnostic code, message or hint changes; no new exit code

**Scale/Scope**: about 210 code literals in src/mgl; 17 stages

## Constitution Check

- I toolchain (C++/CMake, no Python tooling) PASS; II offline deterministic core (no I/O, no threads in mg_core) PASS;
  III engines untouched PASS; IV MIDI correctness untouched PASS; V test-first: three named tests registered before the
  module PASS; VI honest claims: rates are counted with intervals, unreached codes are listed, never imputed PASS;
  VII provenance/MIT: hand-written seeds only, no copied music PASS. Post-design re-check: PASS.

## Design

Contract: [contracts/diagnostic-registry.md](contracts/diagnostic-registry.md). Data model: [data-model.md](data-model.md).

- `include/midigenesis/mgl/diagnostic_registry.h`, `src/mgl/diagnostic_registry.cpp` (registry table, scan helper,
  JSON export), `src/mgl/diagnostic_census.cpp` (seed table and census) in mg_core.
- Stages: lex, parse, schema, jsonschema, semantic, time, motif, harmony, arrangement, lint, compile, patch, format,
  migrate, decompile, transaction, value, limit (the bounded-collector code). Stage = the code family, except `value`
  (Result categories `mgl.beat`, `mgl.duration`, `mgl.pitch` that callers wrap) and `limit` (`mgl.too_many_diagnostics`,
  `lint.too_many_findings`).
- Production or rule: from the MG-724 table (a production whose `codes` or `follow` lists the code; first in table
  order), else the rule family (`lint.*` rule id itself, or `<stage> checks`).
- Source scan (`scanDiagnosticCodes(text)`): every string literal matching `"(mgl|lint)\.[a-z0-9_.]+"`; literals ending
  in `.` are prefixes; the named non-diagnostic keys `mgl.compiler`, `mgl.seed`, `mgl.source_sha256` (composition
  metadata keys) are excluded with that reason; everything else must be registered.
- Seed kinds and pipelines: `plan` (MGL text or MGL JSON: loadPlanSource, previewCompile, lintPlan, compile with seed 1
  and the MG-166 note limit), `jsonschema` (validateJsonSchema(mglJsonSchema(), value)), `migrate` (detectVersion plus
  migrateJson), `format` (formatSource to text), `tx` (loadTransactionJson), `midi` (decompileMidi on bytes given as
  hex). Span markers: `[[` and `]]` around the offending text in a text template (removed before running; give line,
  start and end column), `{v}` the variant value; JSON seeds give the offending pointer. Variants: i = 0..24 takes
  value `values[i % n]` and, for text, i / n extra comment lines after the header (moves the span down) so locators are
  checked at several lines.
- MG-726 cases: `runGrammarFuzz` with valid and stability off, k = 5 per class; each invalid case whose label is an
  exact code counts as a seed instance of that code (span = its labelled line range; Q2 = line in range; Q3 not
  scored, no offending text). Prefix labels are not attributed to a code.
- Scoring (errors only in the primary block): Q1 registered code; Q2 text: same line and column inside the span or
  within one whitespace-separated token before or after (column range from the start of the previous token to the end
  of the next one); JSON: diagnostic path equals the seeded pointer or is a segment prefix of it; Q3 message contains the
  offending text (exact substring, also tried with surrounding quotes removed); Q4 hint non-empty. A seed with no span
  scores Q2 as not scored and is listed as malformed (this is the detectable failure of the spec).
- Report: per code and per stage seeded, reached, hits and scored counts for Q1..Q4 with Wilson 95% intervals (z =
  1.96, 3 decimals); warnings and notes block; unreachable list (code, reason); unreached list (seeded but fewer than 25
  instances reached the code); hint-flag disagreements. Deterministic markdown and JSON.
- JSON export `diagnosticRegistryJson()` (`midigenesis.mgl.diagnostics.v1`): codes sorted, each with stage, severity,
  hint, rule, template, example (first variant text or JSON, clipped to 2 KiB) or unreachable reason. Written with
  `dump(2)` plus LF.
- Tests (tests/r6/mgl/diagnostics/): `registry_check.cpp` (scan of ROOT/src/mgl, planted unregistered code, duplicate
  and bad-stage negatives in memory, seed-or-note completeness), `quality_check.cpp` (census thresholds, a seed with no
  span is reported malformed, unreached detection, determinism, committed table freshness; `--write` regenerates the
  table), `fresh_check.cpp` (committed diagnostics.json equals the export; planted one-byte difference detected;
  `--write` regenerates).

## Assumptions

- Seeds live in a C++ table in mg_core, not in files under tests/r6/mgl/diagnostics/seeds/: the registry export needs
  the seed examples and mg_core does no I/O (reversible lead decision; the plan prompt named a seeds folder).
- The source scan and the table generator are C++ test programs, not Python under scripts/experiments/ (project rule:
  tooling is C++/CMake; the plan prompt named corpus.py).
- The scan scope is src/mgl (code literals in .cpp and .h); wrapper codes in workspace, CLI and MCP are out of scope.
- Codes only reachable from inputs the census cannot build in process cheaply (a base composition with locks, a
  workspace project for transactions, resource exhaustion beyond the default limits) get an `unreachable` note with the
  reason; codes named in the grammar table but with no emitter are marked `dead`.
- Registry severity and hint flag are hand-written and verified by the census (a disagreement fails the test).
- The 25-instance threshold counts reached instances of the seeded code; variants of one template are distinct inputs.

## Known issues

- Analyze round 1 (0 CRITICAL, 0 HIGH): stage list aligned between FR-001 and plan (18 stages, `limit` added to the
  spec); FR-009 (no message or exit-code change) has no task of its own and is guarded by the existing CLI and MGL
  golden tests that stay green (LOW).

- Q2 for lint findings uses the statement location by design of the lint report, so lint codes may score low on Q2;
  this is measured, not fixed here.

- Implement results (2026-12-06): 219 registered codes (143 seeded, 76 unreachable with a reason, 1 of them `dead:`);
  3,575 seed instances plus 30 MG-726 invalid cases; Q1 1.000, Q2 0.684, Q3 0.854, Q4 0.767 (Wilson intervals in the
  generated table). Low Q2 stages (harmony 0.000, time 0.125, patch 0.200, arrangement and motif 0.250, semantic 0.328)
  locate at the statement start rather than the offending token: measured findings for a separate change, not fixed here.
- Reversible decisions: six seeded codes became unreachable notes after the census showed another check reports first
  (mgl.time.meter_bar, mgl.time.meter_range, mgl.time.ppq -> mgl.sem.range/contradiction; mgl.schema.encoding ->
  mgl.schema.json_parse; mgl.sem.unknown_pitch_class -> mgl.parse.bad_key/mgl.schema.pitch) or the code is defensive
  (mgl.compile.clipped, the registry confines engine output); hint flags and the mgl.arr.too_many_tracks severity (warning)
  set from the observation; unseeded codes keep hint `sometimes` (not observed); new seed kind `ast` runs the JSON loader
  directly (mgl.schema.not_object, missing_version, unsupported_version are reached only there, the CLI migrates first);
  `--probe CODE` prints what a seed produces.
