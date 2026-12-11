# dr-s13 missing and partly-done ideas

Slice dr-s13 (wave-2 referee reviews daw and law, fact audits A-E), pin f91f77541. Grouped by theme; each line gives what is still not done.

## Co-editing, locks and recovery
- R-IDEA-41301 (missing): Measure the stale-refusal rate with a scripted interleaving of human commits and agent proposals on one branch (the co-editing case, not turn-taking). Gap: dup-of R-IDEA-7807 (missing). Merge contract tests exist (tests/core_standalone/workspace_merge_conflicts_check.cpp, MG-385) but no interleaving measurement
- R-IDEA-41348 (partly done): Bind locks to authenticated callers rather than roles, so an agent with shell access cannot act as the person through the command line and clear a lock. Gap: No caller authentication.
- R-IDEA-41343 (partly done): Offer machine-applicable fixes for common plan refusals (seven duplicate names, too many tracks for the MIDI channels) in the in-app repair turn, not only through CLI and MCP. Gap: GUI and in-app repair do not use fix-its.
- R-IDEA-41346 (partly done): Report the cause of each failed AI plan (deterministic plan refusal, output truncation, tool-loop limit, uncertain request) instead of one failure count. Gap: No per-cause summary in product runs.

## Export, interchange and DAW work
- R-IDEA-41302 (partly done): Make articulation (note length, legato, staccato), continuous controllers, pitch bend, sustain pedal and per-note expression (MPE or MIDI 2.0) settable in the plan and written to the exported MIDI, and measure them there. Gap: Per-note expression (MPE/MIDI 2.0) and pedal are not covered; measurement on the exported file is missing.
- R-IDEA-41306 (partly done): Bridge MidiGenesis into a DAW (plug-in or project-format export) and bring DAW-side MIDI edits back into the workspace history, since history, branches, locks and provenance end at export. Gap: No plug-in or project export; no re-import of DAW edits into history.
- R-IDEA-41323 (partly done): Keep percussion, every tempo and key change, duplicate pitches and per-note chord durations in MusicXML export where the format allows, instead of dropping them. Gap: Percussion, per-note chord durations and duplicate pitches.
- R-IDEA-41308 (missing): Write an AI-involvement mark into exports (SMF copyright and text meta-events, MusicXML encoding/identification fields) and test that it survives DAW import. State whether EU AI Act Art. 50(2) machine-readable marking applies to symbolic output. Gap: dup-of R-IDEA-7787, R-IDEA-30349 (missing). git grep at f91f77541 for a copyright meta-event or MusicXML rights/creator writer in src: none (src/midi/smf.cpp writes title, key text and markers).
- R-IDEA-41332 (partly done): Make seeded output independent of the C math library (log, cos, sin, exp, pow in samplers and engines) so a song is byte-identical across math-library versions and platforms. Gap: Remaining std:: calls in some engines; no cross-platform hash check.

## Generation from a brief
- R-IDEA-41314 (partly done): Let every specialist role profile act in the AI song flow (the harmony, percussion, counterpoint and expression specialists were never dispatched by the coordinator), or say which profiles never run. Gap: Harmony, percussion, counterpoint and expression specialists are not dispatched.
- R-IDEA-41321 (partly done): Tag THEME and MOTIF occurrences from MGL into the compiled song so theme recurrence is measured for MGL songs instead of reported unknown. Gap: Compiler-side motif tagging is pending in MG-1070.
- R-IDEA-41326 (partly done): Warn on fractional values given to integer parameters instead of truncating silently, and make lead engines follow the chord under each note. Gap: Chord-following is opt-in; defaults stay chord-blind.
- R-IDEA-41339 (missing): Let structured generation take the requested duration (and metre) of the brief instead of falling back to the preset default length (77.8 s for a 180 s request). Gap: dup-of R-IDEA-30949 (missing): src/cli/main.cpp at f91f77541 has no --metre or --duration option
- R-IDEA-41340 (partly done): Never let a default "Tempo: 120 BPM" (or metre) line override or masquerade as the tempo the person stated; send defaults only as marked defaults. Gap: Unstated tempo and metre still sent as plain lines.
- R-IDEA-41341 (partly done): Keep the brief duration through to the plan so an AI song for a 60-second brief is not 20 bars long, and fit or warn on length. Gap: No automatic fit.
- R-IDEA-41342 (partly done): Stop local-model reasoning from consuming the output budget and cutting off plans (about 95% of output tokens were reasoning). Gap: No budget rule or measurement.
- R-IDEA-41349 (missing): Add a tuning table or microtonal engine and say plainly that the 52 genre profiles cover Western popular, art and jazz idioms in 12-TET. Gap: dup-of R-IDEA-20307, R-IDEA-30922 (missing): git grep microton, tuning table, scala in src and include: no hits
- R-IDEA-41359 (partly done): Never use a similarity screen as a revision target, since revising until a weak detector passes selects edits that evade it. Gap: No explicit exclusion or test.

## Arrangement and evaluation measures
- R-IDEA-41305 (missing): Treat per-section track activity (MUTE, per-section IN, DENSITY: which layers play, kick withheld before a drop) as arrangement targets, confirm the compiler realises them, and compare section activity with a human reference. Gap: dup-of R-IDEA-7816 (missing), R-IDEA-30364 (partly done: riser engine and automation lane exist). No MG/RP id or backlog row for a per-section activity check against a reference.
- R-IDEA-41310 (missing): Check low-end and pitched-drum collisions between parts (a pitched 808 kick against the bass; octave and harmonic overlap), not only score pitch-range overlap of pitched tracks. Gap: dup-of R-IDEA-30367 (missing). git grep masking and collision in src/analysis at f91f77541 finds no rendered-masking or pitched-drum check.
- R-IDEA-41311 (partly done): Define multitrack coordination by measures a test can use: onset alignment between generated parts against a shuffled-pairing reference, plus pitch-range overlap. Gap: Shuffled-pairing reference is missing.
- R-IDEA-41337 (partly done): Take gameable metrics (leap recovery, accent alignment) out of the critique fitness and fix the energy-arc objective that was unknown on every piece. Gap: Gameable metrics still in default critic lists.

## Provenance, rights and screening
- R-IDEA-41307 (missing): Record which notes or tracks the person and which a model wrote (per-note or per-track attribution), not only per revision. Gap: dup-of R-IDEA-7789, R-IDEA-30373 (missing). Provenance is per revision (provenance badges)
- R-IDEA-41354 (partly done): Rename originality screening to reference-overlap screening, weight n-grams by how common they are, and evaluate the screen on adjudicated real cases with a stated (precision-weighted) operating point, not only on synthetic planted copies. Gap: Commonness weighting, adjudicated evaluation and the rename.
- R-IDEA-41355 (missing): Screen the model-written THEME and MOTIF sequences offline against public-domain tune collections (cutoff fixed in advance) as a lower bound on memorised melodies. Gap: dup-of R-IDEA-30347, R-IDEA-30426, R-IDEA-30514, R-IDEA-21900 (missing): the shipped screen compares only with caller-given references
- R-IDEA-41356 (partly done): Link a revision compiled from a model-written MGL plan to the model request, so the record says which material a model wrote (the model label is accepted only on agent patches and approvals). Gap: No model label on mgl_compile revisions.
- R-IDEA-41357 (missing): Ask the person, before sending imported or third-party tracks to a provider, to confirm they may send that material; consent to send is not a licence check. Gap: dup-of R-IDEA-7443, R-IDEA-30548, R-IDEA-20818 (missing): git grep rights in src/ai/consent at f91f77541: none
- R-IDEA-41358 (partly done): State a licence per artifact class before release (MIT code; provider output terms for model-written plans and MIDI; SoundFont licences) and note that model-written motifs were not screened. Gap: Model-output terms not stated.

## Research records and paper tooling
- R-IDEA-41312 (missing): Check the paper for in-text citation keys that resolve to more than one reference (two "Gao et al. 2023", two "Yang et al. 2026") and require a/b suffixes. Gap: git grep at f91f77541 in scripts and tools for citation-key disambiguation (disambig, 2023a, ambiguous key): none
- R-IDEA-41335 (partly done): Commit every experiment harness and analysis script before its run and log every command it issues (the X4 harness and the X8 analysis were committed after the run, and 360 analyze runs were not logged). Gap: No enforced check that every spawned command is logged.
- R-IDEA-41336 (missing): Keep independent verification reports in the repository with the record they verify, not in a session scratchpad. Gap: docs/lab/paper/ledger.json:3265 at f91f77541 cites "scratchpad x8-verify.md" as the independent verification evidence for RP-164
- R-IDEA-41353 (partly done): Check every bibliography entry automatically against Crossref, arXiv and DataCite (author list and order, title wording, venue, version) instead of by hand. Gap: No automated author-order or title comparison.
