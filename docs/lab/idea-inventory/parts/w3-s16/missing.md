# w3-s16 missing and partly-done ideas, by theme

Slice 16: the REV-09 to REV-14 research audits at pin f91f77541. Ids R-IDEA-11600..11653.

## Editing under locks and revisions

- R-IDEA-11600 (partly done): the stale check compares the whole branch head. A valid edit to another part is refused. The fix is to check only the parts the proposal declares.
- R-IDEA-11602 (partly done): one CLI commit can clear a lock and rewrite the locked unit. Lock clearing should be a separate step.
- R-IDEA-11603 (partly done): promotion uses a three-way merge, but no test covers edits made to main while a draft runs.
- R-IDEA-11632 (missing): song.propose_change is fuzzed through MCP only, not on the in-app path.

## Recovery and portability

- R-IDEA-11605 (partly done): saving is tested with process kills and simulated write failures, but never with a real power cut.
- R-IDEA-11606 (partly done): archives open across app versions. No check moves an archive to a second machine.

## Generation controls a musician feels

- R-IDEA-11640 (missing): most engines ignore the seed for pitch, so re-rolling gives the same melody.
- R-IDEA-11627 (partly done): transitions are opt-in only, so default songs have no fills at section boundaries.
- R-IDEA-11637 (partly done): energy ramps now work, but density accepts whole numbers only.
- R-IDEA-11650 (partly done): no check yet shows that the same plan and seed give the same notes on Windows, Linux and macOS.

## Import and export

- R-IDEA-11636 (partly done): exported MIDI keeps the exact key but loses the chord map, section energy and tension, and motif tags. Roles are guessed from the instrument program on re-import.
- R-IDEA-11638 (partly done): only the evidence tool reads MusicXML. The product cannot open a MusicXML file.

## Albums

- R-IDEA-11614 (partly done): there is no `album links` command, so cross-track motif links cannot be measured.
- R-IDEA-11630 (missing): the near-duplicate guard cannot tell a shared song bible from a copied track.

## Musical checks that misread songs

- R-IDEA-11645, 11646, 11647 (missing): chord_tone_ratio counts on-beat notes only and returns unknown on humanised timing. scale_alignment ignores key changes. meter_coherence reads the metre of bar 0 only. Songs that modulate, change metre or are played loosely are scored wrongly.
- R-IDEA-11642 (missing): theme_recurrence is unknown for every MGL song because the compiler does not tag theme notes.
- R-IDEA-11643 (missing): voice metrics pair voices by register rank, not by real parts.
- R-IDEA-11626, 11644, 11648, 11649, 11629 (partly done): the cadence checks use one key per song, read the chord map instead of notes and treat a half cadence like a perfect one. Drums dominate the rhythm counts. Hook metrics need a section labelled "chorus". Chord fit uses the chord at each note's onset, and the 0.5 pass line is uncalibrated.

## Provenance, cost and run tooling

- R-IDEA-11609 (partly done): songs carry no model label for plan-written parts and no attribution per note or track.
- R-IDEA-11611 (partly done): latency is an optional audit field. The product reports no latency figures.
- R-IDEA-11613 (partly done): tool calls are recorded but never counted as offered against used.
- R-IDEA-11612 (missing): analyses have no `--max-seconds` time limit.

## Study design

- R-IDEA-11620 (missing): paid arm D has no registered check that it asked for exactly k plans and stayed within the matched budget.
- R-IDEA-11617 (partly done): B' is in the protocol. The C-x context control waits on MG-1103 and MG-1044.
