# dd-s35 missing and partly-done ideas

## Role token limits and tool calls (generate)
- R-IDEA-43500 (missing): specialist max_tokens literals (600/400/400/800) override the configured role budget; they should be settings, and the run record should report them.
- R-IDEA-43501 (missing): a tool call cut off at the token limit is reported as response.tool_input, the same code as malformed input; split the code and withhold tools when the allowance is too small.
- R-IDEA-43504 (missing): a billed plan call that ends provider_failed leaves no recorded cause; record and announce it (proposed amendment to MG-1128).

## Failure records and taxonomy (recover, study audit)
- R-IDEA-43505 (partly done): plan cells keep code and position only, not the redacted rejected answer and repair diagnostics; full-song stage files do keep refused turns.
- R-IDEA-43506 (missing): the error taxonomy pools sources; add per-source counts per code.
- R-IDEA-43507 (missing): grammar-constrained MGL decoding for local models; measure on a mock first.

## Melody engines (generate)
- R-IDEA-43510 (partly done): search_cadence_target's half cadence always targets the dominant degree; pick it from the bar's chord (MG-621 fixed only the 3/4 infeasibility).

## Paid-run operation and study tooling
- R-IDEA-43512 (partly done): pause gating lives in untracked driver scripts with mixed markers and wordings; it needs one tracked, tested gate.
- R-IDEA-43514 (missing): outcome classes and "reached the model" are assigned by hand; an evidence-tool step should assign them.
- R-IDEA-43515 (partly done): the response model is recorded, but only local smoke runs flag a mismatch; flag it per cell and per song.
- R-IDEA-43516 (missing): no per-segment settings manifest (binary sha256, model, effort, driver version, key label).
- R-IDEA-43518 (partly done): cells-file integrity checks exist only as lab Python; port them to mg_evidence with the b95 fixtures.

## Discovery lab
- R-IDEA-43519 (missing): promoted presets never reach the product, and promotion has no owner review.
- R-IDEA-43520 (missing): a cycle with no candidate inside all bands has no follow-up and does not name the blocking band.
