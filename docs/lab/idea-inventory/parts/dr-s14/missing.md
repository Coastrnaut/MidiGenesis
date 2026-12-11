# dr-s14 missing and partly-done ideas (pin f91f77541)

## Plan writing and repair (generate)
- R-IDEA-41400 (partly done): lint probes register span, but not every engine precondition is guaranteed before compile; a validated plan can still fail with mgl.compile.engine_failed.
- R-IDEA-41402 (missing): engine parameters have no integer or enumerated types; non-integer values are truncated silently and two "density" constructs share a name.
- R-IDEA-41405 (missing): the plan model is given examples but not the MGL grammar, which the cited DSL work found more helpful than constrained decoding.
- R-IDEA-41406 (partly done): the drum energy dead zone is fixed (MG-653), but plan authors are still not told which parameter values give distinct output, and no lint flags contrasts that realise identically.
- R-IDEA-41410 (partly done): the repair turn now sends messages, hints and a lint report, but not the rejected plan; the codes-only prompt version is still selectable.
- R-IDEA-41412 (partly done): unreported structured-output and tool support is assumed, not probed or shown as unverified.

## Editing and locality (edit)
- R-IDEA-41407 (partly done): decompilation returns harmony and exact-note PATCHes, not the engines or themes a musician would want to keep editing.
- R-IDEA-41409 (missing): no test that an edit to one track-section cell leaves the others unchanged; renaming a track or section changes its notes without warning.
- R-IDEA-41411 (partly done): MG-364 marks work stale by declared reads, but commit-time acceptance of an older proposal whose reads are untouched is not shown.

## Determinism across machines (hear, recover)
- R-IDEA-41414 (partly done): the Gaussian sampler is portable, but humanisation's sine arc and several engines still call the platform maths library.
- R-IDEA-41415 (partly done): the X1 census runs in CI; X8 replay and pinned hashes for chaotic engines do not.
- R-IDEA-41418 (missing): no test that LF and CRLF copies of a plan compile to identical MIDI.

## Records and archives (recover, export)
- R-IDEA-41403 (partly done): per-attempt reasons are stored, but no failure class per cell and no rejected-attempt text outside opt-in transcripts.
- R-IDEA-41421 (missing): call records lack sampling settings, local model file checksum and runtime version.
- R-IDEA-41416 (partly done): a release-folder manifest exists (MG-1012), but no committed generator of the paper's all-experiment manifest; an archival deposit is an owner decision.
- R-IDEA-41423 (partly done): archives carry a schema version, but there is no cross-machine round-trip test and no schema description inside the package.

## Research
- R-IDEA-41404 (missing): no schema-constrained JSON-plan arm and no check that the MGL schema fits providers' schema subsets.
