# Research: engine preconditions in validation (MG-1258)

## Decision 1: reuse the strict compile instead of listing engine preconditions

- Decision: after the generator-free stages pass, run `mgl::compile` once (seed 1, `engineFallback = false`, same base)
  and keep its error diagnostics.
- Rationale: preconditions live inside each engine (`src/generators/rhythm_arrangement.cpp`: bass, accompaniment and pad
  ranges; melody ranges; arpeggio specs, about 20 checks). A second list would drift; the compile is the definition of
  "compile succeeds". It also covers patch application (`mgl.patch.overlap` appears only after notes exist).
- Alternatives: a static precondition table per engine (rejected: duplicate rules, misses future engines); running only
  the engine cells (rejected: duplicates the compile's context set-up, misses patches).

## Decision 2: error, judged against the strict compile

- Decision: the compile errors are validation errors with their own codes.
- Rationale: AC-1 asks for a refusal with the same code; the benchmark (X8) compiles strictly. The default compile's
  fallback is an announced degradation, not a success the plan author chose.

## Decision 3: where the stage lives

- Decision: in `checkPlan` (editor.cpp), not in `previewCompile`.
- Rationale: `previewCompile` is documented generator-free (MG-160) and serves `inspect`/dry runs; every validation
  surface already goes through `checkPlan` (MG-831). The CLI's `validate` reads `check.preview`, so the stage also updates
  the preview copy (diagnostics and ok).

## Decision 4: bounds

- Decision: run only when `preview.ok` and `preview.estimate.withinLimits`; add errors only.
- Rationale: no second error for a plan already refused; no unbounded compile; warnings of valid plans unchanged.

## Planted failures (tests)

- P019-style plan (bass REGISTER C2..G2): must fail with `mgl.compile.engine_failed` (fails today: ok true).
- Same plan with C2..C3: must stay ok (false-positive guard).
- Theme note plus PATCH NOTE at the same pitch and time: `mgl.patch.overlap`.
