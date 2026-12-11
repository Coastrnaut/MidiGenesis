# dr-s06 missing and partly-done ideas (pin f91f77541)

## Headless parity gaps (parity map and action audit)
- R-IDEA-40600 (partly done): production MIDI export exists in the GUI and the file-based legacy CLI, not as a studio export format on a revision.
- R-IDEA-40601 (missing): guided export (export assistant) has no headless route.
- R-IDEA-40602 (missing): local, provider-free Make variations and Regenerate selection have no headless command; the audit maps them to the provider-based role run.
- R-IDEA-40603 (missing): the CLI accepts a whole candidate only; the panel accepts a selection.
- R-IDEA-40604 (missing): CLI proposals and panel candidates are different records, so a rejection in one route is not seen in the other.
- R-IDEA-40605 (missing): four new-song routes use different generate steps; the same brief can give different songs.
- R-IDEA-40606 (partly done): headless users can restore a named version but have no step undo/redo.
- R-IDEA-40608 (missing): the GUI saves one API key; the CLI manages a key ring.
- R-IDEA-40609 (missing): the evaluation panel export is its own table, not the registry report.
- R-IDEA-40610 (partly done): lock add/remove are mapped cli_only although the GUI region lock panel calls the same functions, so they get no golden test.
- R-IDEA-40611 (missing): no album view in the studio window; all album commands are CLI-only.
- R-IDEA-40613 (partly done): no plain audio render of a revision in the studio family.

## Audit and documentation upkeep
- R-IDEA-40612 (missing): 34 audit rows still say planned under passed features; the audit should check planned ids against the ledger.
- R-IDEA-40614 (missing): 11 metric scope strings describe the old Lead-track melody rule, not the MG-617 source the code uses.

## Metric behaviour
- R-IDEA-40615 (partly done): strong beats in the melody-fit guards and SNAP are right only for 4/4.
- R-IDEA-40616 (missing): four baseline metrics return placeholder values (0, 0.5, 1.0) instead of unknown when there is no evidence.
- R-IDEA-40617 (partly done): audio descriptors measure the oscillator preview, not the approved SoundFont render.
- R-IDEA-40618 (missing): bar, interval and beat caps truncate long songs without a flag.

## MGL constructs that do not change notes
- R-IDEA-40619 (partly done): VOICING is recorded intent and warns no-effect (MG-637 decision).
- R-IDEA-40620 (missing): FOLLOW TRACK is validated but changes nothing.
- R-IDEA-40621 (partly done): cadence goals are checked only for roman-numeral harmonies.
- R-IDEA-40622 (partly done): ENERGY TO ramps velocity only; engines get the start energy.
