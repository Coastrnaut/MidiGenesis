# Research: MG-4050

## R1 Survey: what the history check says on songs that open and save today
To fill from the built binaries before the code is final (lead 2026-12-22). Inputs: the committed archives
(tests/fixtures/r6/archive/*.mgarchive) restored, the committed .mgproj files imported, MIDI and MGL song fixtures imported,
a composed song, and the songs of the existing checks that already assert `verifyGraph(true).ok()` (branch creation,
candidate promotion, history integration, MIDI reimport, named versions, persistent undo, revision graph, gesture
reapply). Result table: song, versions, findings, time.

## R2 Full check in the guard
- Decision: verifyGraph(true) (content and commit records), once per writing command before the first write.
- Rationale: the ledger's planted fault (a commit-record letter) is found only with content; the cheap form misses it.
- Alternative: cheap form in the guard (misses AC-1).

## R3 Where the code goes
- Decision: in ws_cli.cpp (the command line's validate, health and guard); health.cpp and service.cpp unchanged.
- Rationale: the facts are gathered by the host (health.h: "integrity come from the host's probes").

## R4 Refusal text
- Decision: `ws.health.corrupt` message + "; first problem: history: <code> <subject>; N problem(s) in all. The song still
  opens read-only (info, history, export --revision R); export an intact version, or restore a backup into a new folder
  (midigenesis_ws restore BACKUP --into NEWDIR; in the studio File > Restore Backup as New Workspace)".
