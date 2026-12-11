# dr-s05 missing and partly-done ideas

Source: docs/lab/reference/cli/command-catalog.md at pin f91f77541 (read in full, lines 1-18715).

## Uncalibrated checks (thresholds that are reported but not trusted)

- R-IDEA-40507 (partly done): adherence chord fit is reported with a fixed threshold marked uncalibrated and kept out of the pass/fail outcome, so a melody that clashes with its chords can still pass. No calibration item was found in the ledger.
- R-IDEA-40508 (partly done): the originality screen's 0.35 hit threshold is uncalibrated until E04 (MG-770, pending), and the export package's screen reports not_screened because no reference sources ship.

## Recorded design limits (not missing; listed for reviewers)

- R-IDEA-40502 (rejected or superseded): the headless CLI runs only offline, mock and replay providers. Claude and local Qwen are used from the studio window, by design (docs/cli/provider-state.md:4-7).
