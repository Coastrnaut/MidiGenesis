# dd-s33 missing and partly-done ideas

Source for every row: docs/lab/research-review-audit/rulings-2026-12-10.md at f91f77541. Status checked against the main ledger copy 69bdf1c16, origin/main code and origin/main docs/lab/engineering/backlog.md.

## Paid runner: accounting, resume and refusals
- R-IDEA-43316 (partly done): the key ring and the shares book differently (truncated answers, worst-case estimators, cumulative per-cell usd). Backlog has only the reservation journal (backlog.md:110); MG-1079 covers the reserve, not the rest.
- R-IDEA-43317 (missing): resume treats a cell refused for spend before any token as done, and drivers kept sending after refusals. The backlog rows (115-116) have no id yet.
- R-IDEA-43318 (missing): dry-run and pre-flight refusals have no reason codes, so drivers match text. One invalid pattern silently stopped a fallback.
- R-IDEA-43334 (missing): resume after a reboot cannot list dispatches that have no result, and cannot tell a cell with output on disk from one that was only billed.
- R-IDEA-43335 (partly done): the wire rows already hold the fields, but spend totals do not split billed from booked.

## aisong observability and honesty
- R-IDEA-43302 (partly done): result.json does not record validator pass or lock violations, and MG-1128's acceptance does not name them.

## Evidence pipeline
- R-IDEA-43304 (implemented for E32 only): the non-finite guard is not applied to other analyzers.
- R-IDEA-43305 (missing): an analysis_error records only the bare reason string (backlog.md:109, no id).
- R-IDEA-43319 (missing): run-all sub-runs a closure that can include sealed or paid entries. There is no guard and no staged-record mode.
- R-IDEA-43320 (missing): there is no profiler to tell a slow analysis step from a hang.

## Album and generation workflows
- R-IDEA-43310 (missing): there is no album links command, the album bible is narrow, and the two E31 arms are identical by construction.
- R-IDEA-43324 (missing): the rock, lofi_hiphop and rnb recipe role-pairing failures have no id.
- R-IDEA-43325 (partly done): MG-678 checks sections, length and tempo. Key, metre, stated ranges and tolerances are not checked.

## Statistics and listening
- R-IDEA-43315 (partly done): the spearman_halfwidth clamp is in the code but not in any contract.
- R-IDEA-43321 (partly done): the reimport_equal split and the native fault judge are not allocated.
- R-IDEA-43327 (partly done): the fade-relative onset check for the oscillator path is not in MG-1140's acceptance.

## Process and research
- R-IDEA-43329 (partly done): the extended test tier has no checklist rows tying it to X06, H2 and rc.2.
- R-IDEA-43330 (partly done): the secret sweep record is not yet made, and the briefs still use pathspec holdout excludes, which leak on this Git build.
- R-IDEA-43331 (partly done): the outcome-blind field rule is followed by hand. There is no reader that only prints allowed fields.
- R-IDEA-43332 (partly done): lane guards still match processes by path pattern instead of their own PIDs.
- R-IDEA-43333 (partly done): driver log fields (key, attempt suffix, planned range, the other lane's line) differ from driver to driver.
- R-IDEA-43336 (partly done): blob-byte hashing and eol=lf are ruled but not verified at this pin.
- R-IDEA-43337 (partly done): some of the six study-design actors (G-1..G-6) may still be unnamed.
- R-IDEA-43338 (missing): there is no redesign of the under-clustered key-estimation entry.
