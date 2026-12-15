# MG-3598 · Read-only chart analysis

A musician can inspect a supplied industrial or funk chart before deciding whether to edit it. Studio and MCP expose the same Qt-free observation object. No provider, generation, grading, project write or implicit reference library.

## Contract

1. Expand into a temporary score with the existing timing and trim rules. Refuse an empty or unusable score and missing or unknown weights. Report recoverable reader findings as a count. Keep raw source and live score untouched.
2. Name the explicit weight profile and composite including coverage and exclusions. Estimate harmony from pitched notes only. No inferred chord map. Report section counts and measured metrics. Use "unknown" when evidence is absent.
3. Report each lead independently, including silent leads. Use the top note per onset within one lane. A step moves one or two semitones. Exclude repetitions from the denominator. A single triad explaining all distinct pitch classes with at least four onsets and no steps is a possible broken chord, never a verdict. Compare used pattern bar counts only to an explicitly supplied harmony loop. Phase drift and melody observations are hypotheses.
4. Optional likeness uses only explicitly chosen approved references. Compare onset contours with the existing six-interval fingerprint. No reference or insufficient data means unknown. Never expose source excerpts or make an originality claim.
5. Expose studio chart analyze FILE --dialect industrial|funk --weights PROFILE [--loop-bars N] [--references FILE] and read-only chart.analyze with inline references. No role change. References are an array of {id,dialect,source,provenance}, at most eight, with original or approved: provenance. No file access through MCP.

## Verification

Check empty and percussion-only inputs, unavailable metrics, multiple leads, triads versus non-triads, aligned and drifting patterns, malformed references, self comparison, MCP equivalence and protected state. Exercise all 400 supplied local charts by dialect. Report process outcomes and missing inputs separately. No listening or quality inference.
