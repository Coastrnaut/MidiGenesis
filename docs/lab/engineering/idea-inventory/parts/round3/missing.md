# Round 3 idea inventory: missing and partly done (WIP)

Status: work in progress, paused for the usage limit. All 334 files are covered in coverage.tsv and 668 ideas are in
ideas.tsv (IDEA-5000..5667): 372 implemented, 7 ledgered, 86 partly done, 173 missing, 30 rejected or superseded.
Not yet done: cross-chunk duplicate merging in ideas.tsv, and the second deliverable round-refs.tsv (census of
"round" references outside docs/lab) with its summary here. Full per-item rows are in ideas.tsv (filter status).

## Themes (one line each; ids in ideas.tsv)

- Built but unreachable UI: the provider handoff dialog (MG-461) is never opened; the authorship badge (MG-471) is
  not placed; piano-roll selection never feeds region instructions or inline correction (setChosenNotes has no caller).
- Production gaps behind passed features: critic findings recorded only from tests (recordCriticFindings); live
  provider path does not require a DispatchPermit; no studio dialog for retry after a provider limit pause (MG-493).
- Large-song performance: 1M-note frames, ~171 ms commit (target 100 ms), multi-second save/undo/open/import, no
  level-of-detail drawing, workspace open and generator preview on the UI thread, no import progress or cancel,
  no designated reference host; gate manifest still lists the raised 256 MiB import limit as a blocker.
- Owner hardware and human checks never run, with no follow-up item: real MIDI devices, GPU and Remote Desktop,
  power-cut test, audio output and SoundFont listening, clean-machine/VM, Narrator/high-contrast/FastPass walkthroughs
  (14 Round 3 entries still have pending real validation); evaluation/records holds only a README.
- Accessibility: Axe.Windows findings from Qt's UIA bridge (5 default, 35 classic) untracked; no contrast-theme colours
  on piano roll and timeline; Edit splitter not keyboard-operable; WCAG2ICT 1.4.3/2.4.13 text unread.
- Wording and glossary: UI still says Jobs/Variations against the glossary's Tasks/Alternatives; Windows-only wording
  ("Windows Credential Manager") on Linux/macOS; message catalogue (20 messages) mostly unwired; local servers still
  described as "Requests stay on this computer".
- Provider privacy follow-ups: missing retention wording in the Claude disclosure, no privacy-notice link in consent,
  no Covered Model retention shown in role routing, no provider audit tamper evidence, no secure erasure of cleared
  data (copies remain in WAL, backups, exports).
- Data safety: legacy .mgproj crash prompt is yes/no and No deletes the journal; several multi-record writes use two
  transactions (candidate+record, plan session+start, correction child+lineage); stale same-base candidates refused
  instead of rebased; encryption of portable transcripts and backups undesigned in the ledger.
- Shell consolidation: provider settings still duplicated across five surfaces; no plan to retire the classic shell
  and single-track roll; ~200 capability-map rows stale ("Not yet placed"); Studio 2.0 journeys (edit, revise,
  recover, export) not re-measured; AI composer tab row overflows.
- Smaller items: MIDI recording extras (metronome, count-in, latency compensation), no GUI to name versions, active
  branch not remembered, no ZIP64/compression, MusicXML without harmony, Ctrl+F bound twice, ux_inventory splits
  "Ctrl+," on the comma, 32-bit bar index in TimeMap::tickToBar, scheduler has no aging, SQLite vendoring decision open,
  ADR R3-0001 still Proposed, handoff commands call removed scripts.
