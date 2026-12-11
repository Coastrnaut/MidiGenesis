# w4-s23 missing and partly-done ideas

Slice w4-s23 (round-3 and round-4 literature reviews C19, C20, C01..C11), pin f91f77541. Grouped by theme; each line gives the reason it is not done.

## Originality and reference screening
- R-IDEA-22301 (partly done): the reference screen compares 6-grams of each track's top line only; re-rhythmed, ornamented, re-harmonised and inner-voice borrowings are not compared.
- R-IDEA-22303 (missing): the diversity search calls the batch diversity analysis with an empty reference list, so candidates are never screened against approved references.

## Reproducibility and portability
- R-IDEA-22304 (partly done): deterministic output hashes are checked on one machine and one build only; no second-machine or second-build comparison.
- R-IDEA-22337 (partly done): archive portability is tested on one machine in a clean folder and profile; no second-machine or other-app-version import.
- R-IDEA-22338 (partly done): the archive manifest names a schema id and version, but no table description travels inside the archive.
- R-IDEA-22335 (partly done): the pending E07 roundtrip uses in-house methods only; no named third-party reader re-imports MIDI or MusicXML exports.

## Storage durability
- R-IDEA-22331 (partly done): fault tests cover process kill, simulated write errors, page-limit disk-full, locks and permissions; failed fsync and real power loss are untested.

## Export fidelity
- R-IDEA-22336 (partly done): velocities are reported as not represented in MusicXML; no dynamics markings are written.

## Agent and critique design
- R-IDEA-22309 (partly done): no call-budget-matched control (validator feedback vs validator-screened resampling) has been run in music.
- R-IDEA-22316 (partly done): role teams have not been compared with one budget-matched agent following the same role split.
- R-IDEA-22317 (partly done): nothing warns when the critic runs on the same model as the generator.
- R-IDEA-22318 (partly done): outputs of separate agents are not checked against the shared plan's declared commitments before merge.
- R-IDEA-22320 (partly done): validator feedback does not always name the violated rule and its location.
- R-IDEA-22321 (partly done): a model's completion claim on an unmeasured part is not refused.
- R-IDEA-22322 (partly done): failed long runs are rerun whole; no repair from the earliest failing step in the trace.
- R-IDEA-22325 (partly done): the revision check is not fully hidden from and locked against the reviser.
- R-IDEA-22326 (missing): revision round limits are fixed, not set per constraint family and model from measured round curves.
- R-IDEA-22310 (partly done): no check that engine content responds to its position in a form template (cadences and long notes at phrase ends).

## Edit safety
- R-IDEA-22324 (partly done): AI edits are not bounded to a range or diff, so a malformed edit can replace the whole score.
- R-IDEA-22330 (partly done): commits check locked material only; unlocked material outside the declared target scope is not checked.

## Network and privacy
- R-IDEA-22340 (partly done): redirects are refused and addresses re-checked, but user-added allowlist hosts get no relay or forwarding warning.

## Provider evaluation records
- R-IDEA-22343 (missing): the comparative benchmark has no seeded interleaved arm order, so drift and cache warm-up line up with arms.
- R-IDEA-22344 (missing): cost records do not label token and hidden-reasoning counts as unverifiable provider statements.

## Paper evidence register
- R-IDEA-22313 (missing): the same work can carry different keys in different claims; no cross-claim duplicate-key check.
- R-IDEA-22323 (partly done): no warning when a link that counted before stops counting after an edit.
- R-IDEA-22341 (partly done): the answer-type legend exists in integrate.py, but equal situations are not checked for equal codes across claims.
