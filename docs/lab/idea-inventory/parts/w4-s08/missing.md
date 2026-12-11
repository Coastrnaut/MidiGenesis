# w4-s08 missing and partly-done ideas (C09 and C10 literature records)

Pin f91f77541. Sources: docs/lab/paper/evidence/literature/C09.json and C10.json, both read in full. All rows are duplicates of earlier inventory rows; both citations are kept.

## Crash recovery and restoration (recover)
- R-IDEA-20800 (partly done): no real power-cut or failed-fsync test; recovery is tested by process kills and simulated write errors only.
- R-IDEA-20801 (partly done): no crash-state replay of reordered writes between flushes; only kills and torn WAL frames.
- R-IDEA-20805 (partly done): restoration fidelity is checked on fixtures; no run over real song histories yet (MG-773 pending).
- R-IDEA-20803 (partly done): per-revision engine version exists, but sampling settings and local weights checksum are not recorded.

## Branches and concurrent edits (edit, hear)
- R-IDEA-20804 (partly done): race tests cover one person and one assistant; no multi-agent or cross-process race.
- R-IDEA-20806 (missing): conflict rate of merges on musical draft branches is unmeasured.
- R-IDEA-20807 (partly done): alternatives can be kept, but there is no side-by-side palette to play and compare them.

## Archive transfer and export (recover, export)
- R-IDEA-20808 (partly done): no real second-machine or second-account archive transfer.
- R-IDEA-20809 (partly done): a cross-version fixture exists; refusing a newer archive on an older app is untested.
- R-IDEA-20810 (partly done): the archive has a manifest and data-only renders but no description of its database tables.
- R-IDEA-20811 (missing): exported MIDI and MusicXML carry no revision, branch or AI-involvement mark.

## Privacy boundaries (generate, other)
- R-IDEA-20816 (partly done): no per-role opt-out for note content and no consent line naming note content as sent.
- R-IDEA-20818 (missing): consent does not ask whether the person may send imported or third-party tracks.
- R-IDEA-20819 (missing): the content of plan payloads, tool results and transcripts is unmeasured.
- R-IDEA-20820 (missing): the quality cost of minimisation and local-only models is unmeasured.
