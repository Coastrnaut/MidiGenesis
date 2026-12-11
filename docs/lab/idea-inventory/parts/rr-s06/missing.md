# rr-s06 missing and partly-done ideas (docs/lab/paper/baseline.md, docs/lab/paper/candidate-studies.md, pin f91f77541)

baseline.md is a one-line pointer and has no ideas. Funding, cap and trigger proposals in candidate-studies.md got no rows.

## Edit checks
- R-IDEA-30603 (partly done): the key scope check in the oracle uses the same Krumhansl-Kessler procedure as the product (an accepted exception), so agreement shows the code matches but not that the key is right. There is no third independent method, and no independent chord labeller for chord-at-bar.
- R-IDEA-30607 (partly done): control P1 (scoped regeneration with locks, no model) is not run until MG-1059 registers its operation in the kit.
- R-IDEA-30614 (missing): no continuity measure (pitch-class overlap, seam jump, copy guard) for an edited span. It is held until the A5 pilot. The MG-756 seam metrics only cover section boundaries.
- R-IDEA-30615 (missing): no groove-similarity companion for drum-only edits.
- R-IDEA-30617 (partly done): the edit study must report wrong refusals and preservation over all briefs. There is no no-repair replay of first responses, even though the kit's replay mode exists.

## AI edit routes
- R-IDEA-30613 (missing): there is no arm-D path where the AI plans a scoped edit with the same declared context the native contextual arm gets. It is held with no id until A5.

## Metrics and export
- R-IDEA-30625 (partly done): metrics that need chords, motifs, roles or planned energy can change or lose their input in exported MIDI. No metric declares what survives export, so the same metric can give a different value in the app and on the .mid.
- R-IDEA-30628 (missing): metric confidence is a sample-size ramp, not a reliability estimate.

## Studies
- R-IDEA-30622 (partly done): only the deterministic planted-fault critic is ledgered. The live-model tool-grounding arms have not been run.
- R-IDEA-30633 (missing): no flat vs hierarchical plan comparison.
- R-IDEA-30634 (missing): no comparison of AI hooks against engine leads and a hybrid.
- R-IDEA-30639 (partly done): local and remote comparisons still confound the model with where it runs. Serving the same weights both locally and hosted has not been run.
