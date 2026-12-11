# rr-s05 missing and partly-done ideas (docs/lab/paper/assertionoutline.md, pin f91f77541)

Re-read of the whole file (1091 lines). 85 of 86 rows repeat earlier rows (dup-of noted in each row's evidence); only R-IDEA-30585 is new.

## Plan writing and checking (generate)
- R-IDEA-30500 (partly done): brief constraints are re-checked after realisation, but an LLM plan's targets are not scored against the brief before notes exist.
- R-IDEA-30502 (missing): grammar-constrained MGL decoding for local Qwen is not compared with post-hoc validation.
- R-IDEA-30504 (partly done): no independent oracle checks at note level that the compiler sets the fields it encodes.
- R-IDEA-30505 (missing): validation does not check engine preconditions or patch overlaps, so a validated plan can still fail at compile.
- R-IDEA-30507 (missing): a tempo written in another beat unit is not converted and shown.
- R-IDEA-30509 (partly done): engine output is not measured for position response (tonic and long notes at phrase ends).
- R-IDEA-30513 (partly done): plan and seed effects on output are not separated.
- R-IDEA-30520 (missing): the musician is not told which engine rules are hard and which are optimised, nor given soft-rule violation counts.

## Scope and repertoire
- R-IDEA-30518, R-IDEA-30566 (partly done): the Western, 12-TET and functional-tonality scope is not stated or warned about for unrepresented traditions.
- R-IDEA-30519 (missing): no tuning table or microtonal engine.
- R-IDEA-30574 (partly done): tempo ranges are now soft, but they are not validated against tempo corpora.

## Editing, locks and branches (edit, recover)
- R-IDEA-30527 (partly done): the stale check compares the whole branch head; no check over declared dependencies catches semantic cross-track clashes.
- R-IDEA-30530 (partly done): AI roles still commit whole-score replacements; typed scoped edits are not available to roles.
- R-IDEA-30534 (partly done): the reviser gates on critic metrics, not on the brief's constraints.
- R-IDEA-30537 (partly done): locks bind agents only; the person on the command line is not authenticated.
- R-IDEA-30539 (missing): draft-branch three-way merge under interleaved editing is untested.
- R-IDEA-30541 (partly done): no power-cut or failed-fsync test of the save path.
- R-IDEA-30542 (missing): per-cell random substreams are not tested for independence; renames and earlier bar inserts change notes.
- R-IDEA-30545 (partly done): archive transfer to a second machine or app version is untested.

## Metrics and ranking
- R-IDEA-30510 (partly done): motif recurrence has no loop-inflation guard.
- R-IDEA-30533 (partly done): no novelty term balances the typicality pull of bands and gates.
- R-IDEA-30536 (partly done): metric guards are not validated per piece against musical judgement.
- R-IDEA-30568 (partly done): no experiment measures how often objective values are unknown or whether ranking changes.
- R-IDEA-30571 (missing): cross-part metrics are not reported against shuffled-pairing and real-music references.
- R-IDEA-30576 (missing): no long-range recurrence measure on MidiGenesis output.

## Expression and arrangement
- R-IDEA-30572 (partly done): pressure is not expressible in MGL; articulation, controllers and MPE are not measured.
- R-IDEA-30575 (partly done): risers, filter sweeps and controller curves are outside the note plan.
- R-IDEA-30577 (partly done): there is no cross-track link command, so the shared-bible album contrast (E31) has no measure.

## Roles and agents
- R-IDEA-30524 (missing): there is no budget-matched single-agent baseline for role teams and no coordination measure between generated parts.
- R-IDEA-30525 (missing): nothing lists which roles can withhold proposals.
- R-IDEA-30532 (partly done): failed attempts keep only an error string unless transcripts are on.
- R-IDEA-30559 (missing): fixed role shares are not compared with adaptive allocation.

## Privacy and provider records
- R-IDEA-30548 (missing): consent does not record whether the person has the right to send imported or third-party material.
- R-IDEA-30549 (missing): the personal content of plan payloads and transcripts is not measured.
- R-IDEA-30551 (partly done): sampling values, a weights checksum and the runtime version are not recorded per call.
- R-IDEA-30554 (missing): no crossed model-by-harness design, and no run of the same weights local and hosted.

## Provenance, originality and export
- R-IDEA-30514 (missing): melodies written by the LLM are not screened against public-domain tune corpora.
- R-IDEA-30578 (missing): exports carry no AI-involvement mark.
- R-IDEA-30579 (partly done): no tamper-evidence or per-note authorship; a song compiled from a model-written plan is not marked model-written.
- R-IDEA-30580 (partly done): the originality screen's error rate is not measured against adjudicated cases.
- R-IDEA-30581 (partly done): no per-class licence statement before release.

## Reproducibility and paper tooling
- R-IDEA-30582 (partly done): the X1 census and portable math exist; there is no X8 census in CI.
- R-IDEA-30583 (partly done): the study artifact still lacks a deposit id, a committed manifest script and a local Qwen repeatability test.
- R-IDEA-30585 (missing, new): integrate.py prints structured no-direct-search records as raw Python dicts (assertionoutline.md:133, 143, 152, 163). It should render them as sentences.
