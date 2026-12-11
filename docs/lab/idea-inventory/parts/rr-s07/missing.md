# rr-s07 missing and partly-done ideas (docs/lab/paper/counterarguments.md at f91f77541)

One file, read in full (688 lines). 70 rows: 10 implemented, 13 ledgered, 11 missing, 34 partly done, 2 rejected or superseded. 66 rows are dup-of earlier rows, mostly from w2-paper-prose. Two rows are new: R-IDEA-30753 and R-IDEA-30763.

## Generating from a brief
- R-IDEA-30700 (partly done): plans can be reviewed and brief constraints are re-checked, but nobody measures how faithfully real briefs become plan targets.
- R-IDEA-30701 (partly done): only tempo and unknown genre names are announced. Other open fields in a brief still fall back to defaults silently.
- R-IDEA-30702 (missing): a candidate that passes every rule but is musically degenerate (for example one repeated pitch) is not flagged.
- R-IDEA-30705 (partly done): sections with the same label share material only when the plan names a theme.
- R-IDEA-30707 (partly done): the boundary-aware transitions are opt-in, and there is no evidence that region regeneration uses the neighbouring sections.
- R-IDEA-30708 (partly done): there is no scope note for 12-TET, the Western profiles and the Global North skew of the measures.
- R-IDEA-30733 (missing): at a token cap the reply is cut off. Nothing forces an answer, and no stopping rule is stated.
- R-IDEA-30734 (partly done): role budgets are fixed shares. A multi-call step is not checked against the budget before it starts.
- R-IDEA-30736 (partly done): a reply that ends normally but leaves out planned parts is not reported as incomplete.
- R-IDEA-30739 (partly done): there is no limit on pool size and no pessimistic selection in evolve search.
- R-IDEA-30744 (missing): there is no upper limit on recurrence, and loops are not told apart from planned returns.
- R-IDEA-30751 (partly done): energy cannot be planned as per-section automation curves (risers, filter sweeps).
- R-IDEA-30753 (partly done, new): diversity search calls analyzeBatchDiversity with an empty reference list (src/evolution/diversity_search.cpp:219), so the project's references are never checked there.

## Editing and recovering
- R-IDEA-30711 (partly done): key and chord estimates come back without a confidence or the nearest alternative reading. Models follow wrong tool verdicts.
- R-IDEA-30713 (partly done): after an edit, only the brief constraints are re-checked, not other properties of the whole song.
- R-IDEA-30714 (partly done): regeneration accepts text instructions but has no named musical controls.
- R-IDEA-30717 (missing): merges compare items only. A part written against chords that have since changed merges without a warning.
- R-IDEA-30719 (partly done): there is no test for a failed fsync with retry, and no real power-cut test.
- R-IDEA-30721 (partly done): drafts cannot be played and compared side by side.
- R-IDEA-30735 (partly done): there is no keyed resend. Providers offer no way to check the state of an uncertain call.
- R-IDEA-30756 (partly done): provenance does not record, per note or per track, whether the person or a model wrote it.
- R-IDEA-30762 (partly done): this pass did not check how import handles key meta-events and zero-length notes.

## Hearing and exporting
- R-IDEA-30747 (partly done): velocity and palette measures do not name the renderer they assume.
- R-IDEA-30748 (partly done): pedalling and microtiming cannot be planned.
- R-IDEA-30755 (missing): exported MIDI does not say that AI was involved and carries no licence marking.
- R-IDEA-30761 (partly done): MusicXML export writes no dynamics.

## Privacy, providers and cost
- R-IDEA-30723 (partly done): network traffic has not been captured at the operating-system level.
- R-IDEA-30725 (partly done): each role's payload does not leave out the content classes it does not need, and the quality cost of minimising it is unmeasured.
- R-IDEA-30726 (partly done): the consent text does not say a provider might use the song for training.
- R-IDEA-30727 (partly done): there is no data-flow policy against side channels.
- R-IDEA-30729 (partly done): local runtime, quantisation and hardware are not recorded, and no task capability probe runs.
- R-IDEA-30730 (partly done): there is no multi-prompt comparison of local and remote LLMs and no crossed design.
- R-IDEA-30731 (missing): usage is not reported per task, and token counts are not labelled as provider-reported.

## Research design and study records
- R-IDEA-30709 (partly done): local repeatability and cross-machine hashes are still pending.
- R-IDEA-30715 (partly done): no rule stops a judge from the author's own model family running inside the loop.
- R-IDEA-30741 (partly done): no test checks whether diversity filtering drops the top candidate.
- R-IDEA-30745 (missing): cross-part metrics have no shuffled-pairing or real-music anchors.
- R-IDEA-30754 (missing): MOTIF and THEME literals written by the model are not screened for memorised melodies.
- R-IDEA-30757 (partly done): the study artefact has no persistent identifier and no RO-Crate packaging.
- R-IDEA-30766 (partly done): the CS-7 comparison of one agent against role agents exists only as a design.
- R-IDEA-30768 (missing): there is no omitted-target baseline for defaults such as 4/4.
- R-IDEA-30769 (partly done): no test shows that the compiler gets bar-duration bookkeeping right by construction.

## Paper record tooling
- R-IDEA-30763 (missing, new): integrate.py:427 cuts Missed-by-worker entries at 400 characters (23 of 41 end mid-sentence), and :425 prints empty Bearing fields (7 entries).
- R-IDEA-30764 (missing): the same contrary entries appear more than once (for example NotaGen, SWE-Bench+ and Characterizing the Failure Modes).
- R-IDEA-30765 (partly done): this pass did not check whether each claim's reviewer fix lists have been applied.
