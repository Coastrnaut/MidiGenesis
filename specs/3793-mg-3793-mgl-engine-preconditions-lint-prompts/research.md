# Research: MG-3793

## R1 Finding every failing cell
- Decision: one compile with `engineFallback = true`; read `CompileResult::familyCounts.fallbacks` (track, section,
  requested, used, code) in order, paired with the `mgl.compile.engine_fallback` diagnostics in the same order.
- Rationale: the compiler already announces each failing cell with its refusal; no compiler change; the fallback hint
  (`gen::fallbackHint`) already states the engine's measured limits next to the section's bars and register span.
- Alternatives: probing each cell with a fixture input (rejected: false positives without the plan's harmony/meter);
  changing the strict compile to continue (rejected: changes MG-1258 behaviour).

## R2 Keeping reports unchanged
- Decision: opt-in option; rule in `rulesRun` only when it reports; `lintRules()` unchanged.
- Rationale: fix-it goldens compare `validate --lint --json` byte for byte; pinned experiment prompts quote `lintRules()`.

## R3 Prompt block source
- Decision: role ranges from `theory::defaultInstrumentFor(role)` for every pitched role (the lint's gate-range default when
  no PROGRAM/INSTRUMENT is given); engine minimums from `gen::measureCatalogLimits(builtin registry)` filtered to
  minBars > 1 or minSpan > 12, sorted by engine id; cached in a function-local static.
- Alternatives: reading engine-limits.md (rejected: product must not read test resources); listing all 293 engines
  (rejected: about 15 KB).

## R4 Opt-in
- Decision: `PlanPromptOptions::ranges = false`; appended after the lessons block for v2/v3 only.
- Rationale: default prompts are pinned and factory approvals bind exact bytes; benefit unmeasured.
