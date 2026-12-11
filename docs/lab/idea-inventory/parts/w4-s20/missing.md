# w4-s20 missing and partly-done ideas (pin f91f77541)

Slice: ten RP-179/RP-180 independent literature verification records (review-round15-*, review-round16-*). Almost every idea here repeats an earlier inventory row (dup-of named in ideas.tsv); this list keeps them grouped for the owner.

## Export and provenance
- R-IDEA-22002, R-IDEA-22050 (missing): no AI-involvement, licence or provenance mark in exported MIDI or MusicXML; EU AI Act Art. 50(2) makes this a live question.
- R-IDEA-22009 (partly done): MusicXML drops are reported but later tempos, keys, chord-member durations and doubled pitches are still dropped.
- R-IDEA-22044 (partly done): provenance is per revision; nothing records which request or person wrote each note.
- R-IDEA-22049 (partly done): provenance records are not tamper-evident (no hash chain or signature).
- R-IDEA-22055 (missing): decompile loses the source engine plan (engine-less tracks with exact-note patches).

## Generation scope and musical behaviour
- R-IDEA-22000, R-IDEA-22020 (partly done): no stated cultural, tuning and repertoire scope; no warning for briefs naming unrepresented traditions; no per-metric scope flag.
- R-IDEA-22001 (missing): no tuning table or microtonal scales; only manual pitch bend leaves 12-TET.
- R-IDEA-22024 (partly done): most non-default genre briefs reached one preset; preset-clustered inference not used everywhere.
- R-IDEA-22039 (partly done): lead engines stay chord-blind by default; chord following is opt-in.
- R-IDEA-22040 (partly done): section energy is not expressed through layer entries, kick withholding or automation curves.
- R-IDEA-22041 (partly done): articulation, pedalling and expressive timing are settable but not measured.
- R-IDEA-22045 (partly done): part-at-a-time generation into an existing song is pending (MG-1059).
- R-IDEA-22051 (partly done): MGL validation does not check engine preconditions, so validated plans can fail or fall back at compile.

## Structure and recurrence measures
- R-IDEA-22015, R-IDEA-22036 (partly done): a plan recurrence ceiling exists, but no style-relative upper bound.
- R-IDEA-22016 (missing): no check that a theme returns after a contrasting section.
- R-IDEA-22017 (partly done): motif recurrence is not measured from the exported notes.
- R-IDEA-22018 (partly done): no long-range structure score of realised output against a human reference.
- R-IDEA-22019, R-IDEA-22021 (partly done): structure measures are labelled diagnostic but not validated against rated structure; invariance checks use one raw tolerance rather than per-metric equivalence margins.
- R-IDEA-22035 (partly done): novelty metrics exist but do not counterweight the typicality pull of bands, the reviser and ranking.

## Editing and concurrency
- R-IDEA-22029, R-IDEA-22046 (partly done): candidate promotion can rebase, but direct commits and workbench accepts refuse every stale base, discarding paid work.
- R-IDEA-22056 (missing): no test that a one-cell edit leaves other cells' random substreams unchanged; renaming effects undocumented.

## AI provider path
- R-IDEA-22003 (partly done): note content goes to roles that may not need it, and the consent text does not name it.
- R-IDEA-22005 (partly done): no per-accepted-plan or per-repair-turn token report.
- R-IDEA-22053 (partly done): no budget rule that keeps reasoning from consuming the plan's output tokens.
- R-IDEA-22054, R-IDEA-22064 (partly done): repair turns omit the rejected plan; failed attempts carry no failure class.
- R-IDEA-22057 (partly done): structured-output and tool support are assumed, not probed, for non-Claude providers.
- R-IDEA-22063 (partly done): wire records lack sampling parameters, a local weights checksum and the server version.

## Determinism and reproducibility
- R-IDEA-22031, R-IDEA-22059 (partly done): humanise, contour wave and other generator files still call the C math library.
- R-IDEA-22060 (partly done): no cross-toolchain or cross-machine output hash census.
- R-IDEA-22025, R-IDEA-22061 (partly done): there is no committed manifest generator, X8 entry, toolchain versions, RO-Crate package or persistent deposit.

## Research studies with no id
- R-IDEA-22004, R-IDEA-22048 (missing): no memorisation screen of model-written motifs against a public corpus.
- R-IDEA-22047 (partly done): the reference-overlap screen has no commonness weighting, no real-case error rate and no stated operating point.
- R-IDEA-22058 (missing): there is no constrained-decoding arm comparing against post-hoc validation.
