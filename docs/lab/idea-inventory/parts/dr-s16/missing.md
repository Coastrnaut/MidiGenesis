# dr-s16 missing and partly-done ideas

Slice: docs/lab/paper/evidence-register.json at f91f77541 (19048 lines, read in full). The ideas come from the literature register only; no run results were read or copied.

## Brief adherence and plan checks
- R-IDEA-41600 (partly done): adherence is not reported per brief target, and there is no all-targets-met rate by number of targets. MG-784 and MG-783 are pending.
- R-IDEA-41604 (partly done): the plan is not checked against the brief before realisation, so a dropped key or instrument is not shown at plan time.
- R-IDEA-41616 (partly done): changing one control can move other properties, and that off-target effect is not a product report. It waits on MG-784.
- R-IDEA-41617 (missing): there is no report when the realiser changes a pitch the person wrote.
- R-IDEA-41614 (partly done): when rules conflict, nothing reports which rule was relaxed.
- R-IDEA-41603 (partly done): the local model does not get grammar- or schema-constrained decoding.

## Editing scope and safety
- R-IDEA-41628 (partly done): a role can claim an edit is done without citing a measurement.
- R-IDEA-41634 (partly done): refused AI proposals are not counted as false refusals or as starved.
- R-IDEA-41637 (partly done): no test measures drift outside the targets over a long multi-turn editing session. MG-1059 is pending.
- R-IDEA-41679 (partly done): the person cannot draw a per-bar tension curve, and candidate bars are not re-ranked toward one.

## Export, archive and reproducibility
- R-IDEA-41640 (partly done): there is no MusicXML round-trip diff and no overfull-measure check on export.
- R-IDEA-41644 (partly done): the portable archive does not carry open-format copies (MIDI, MusicXML) or a schema note.
- R-IDEA-41688 (partly done): byte-identical export is not yet an acceptance check. MG-1012 is pending.
- R-IDEA-41689 (partly done): releases are not deposited in a durable archive. This needs an owner decision because it is publication.
- R-IDEA-41685 (partly done): there is no run-level derivation diff, and no lookup from a bar back to the request that made it.

## Providers, privacy and budget
- R-IDEA-41646 (partly done): only listed personal terms are redacted. Other personal details in a free-text brief are not flagged.
- R-IDEA-41650 (partly done): unsupported settings are not refused before send. MG-1155 is pending.
- R-IDEA-41651 (partly done): there is no consented local-first cascade that offers the cloud after a failed local check.
- R-IDEA-41655 (missing): the model is not told its remaining budget. This conflicts with R-IDEA-42711 (dr-s27), so the owner must choose.
- R-IDEA-41656 (partly done): a role's unused budget share does not pass to other roles.

## Musical descriptors and generation
- R-IDEA-41665 (missing): there is no quality-diversity sweep report over temperature or seed.
- R-IDEA-41669 (partly done): there are no named phrase templates (sentence, period).
- R-IDEA-41673 (partly done): humanise is only on or off, with no profile by metrical position, and swing is a fixed ratio. MG-1063 is pending.
- R-IDEA-41674 (partly done): the default swing ratio does not depend on tempo.
- R-IDEA-41676 (partly done): there is no descriptor for late-song predictability or for depth of hierarchical structure.
- R-IDEA-41678 (partly done): there is no seam check, and no transition regeneration that uses both neighbouring sections. MG-785 is pending.
- R-IDEA-41684 (partly done): the copy screen's miss rate on planted mode-changed copies is not reported.

## Research and paper tooling
- R-IDEA-41621 (partly done): no study compares roles with a single prompt given the same budget.
- R-IDEA-41692 (missing): the evidence register has no duplicate-work check. Same as R-IDEA-42200 (dr-s22).
