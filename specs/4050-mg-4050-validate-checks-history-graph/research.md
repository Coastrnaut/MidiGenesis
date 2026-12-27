# Research: MG-4050

## R1 Survey: what the history check says on songs that open and save today
To fill from the built binaries before the code is final (lead 2026-12-22). Inputs: the committed archives
(tests/fixtures/r6/archive/*.mgarchive) restored, the committed .mgproj files imported, MIDI and MGL song fixtures imported,
a composed song, and the songs of the existing checks that already assert `verifyGraph(true).ok()` (branch creation,
candidate promotion, history integration, MIDI reimport, named versions, persistent undo, revision graph, gesture
reapply). Result table: song, versions, findings, time.

Run 2026-12-23 on fix/history-damage 7b0237fcbe (built midigenesis_ws, `validate --json`; times include the process
start on a loaded machine):

| Song | Versions | validate exit | History findings | ms |
|------|----------|---------------|------------------|----|
| archive:takes-01 | 3 | 0 | none | 860 |
| archive:v1-main-01 | 2 | 0 | none | 1558 |
| mgproj:tempo_key_changes | 2 | 0 | none | 1177 |
| mgproj:planted | 2 | 0 | none | 1602 |
| mgl:main-01 | 2 | 0 | none | 1060 |
| mgl:main-02 | 2 | 0 | none | 1212 |
| mgl:main-03 | 2 | 0 | none | 964 |
| mgl:main-04 | 2 | 0 | none | 1083 |
| mgl:main-05 | 2 | 0 | none | 2528 |
| created | 1 | 0 | none | 1231 |

Second run 2026-12-23 (T010, second reading: the first run covered only main-01..05 of the 24 MGL songs) on
fix/history-damage 3c6dad72bd, the same `validate --json` over every committed song fixture: both archives, both .mgproj
files, all 24 MGL songs of tests/fixtures/r6/main/songs and a created song (29 songs; log
C:/GIT/MidiGenesis-tmp/spec6-logs/history-damage/survey4050-r2.out, script survey4050.sh beside it):

| Song | Versions | validate exit | History findings | ms |
|------|----------|---------------|------------------|----|
| archive:takes-01 | 3 | 0 | none | 551 |
| archive:v1-main-01 | 2 | 0 | none | 709 |
| mgproj:tempo_key_changes | 2 | 0 | none | 299 |
| mgproj:planted | 2 | 0 | none | 164 |
| mgl:main-01 | 2 | 0 | none | 235 |
| mgl:main-02 | 2 | 0 | none | 198 |
| mgl:main-03 | 2 | 0 | none | 510 |
| mgl:main-04 | 2 | 0 | none | 879 |
| mgl:main-05 | 2 | 0 | none | 444 |
| mgl:main-06 | 2 | 0 | none | 339 |
| mgl:main-07 | 2 | 0 | none | 693 |
| mgl:main-08 | 2 | 0 | none | 278 |
| mgl:main-09 | 2 | 0 | none | 640 |
| mgl:main-10 | 2 | 0 | none | 295 |
| mgl:main-11 | 2 | 0 | none | 455 |
| mgl:main-12 | 2 | 0 | none | 450 |
| mgl:main-13 | 2 | 0 | none | 435 |
| mgl:main-14 | 2 | 0 | none | 562 |
| mgl:main-15 | 2 | 0 | none | 827 |
| mgl:main-16 | 2 | 0 | none | 412 |
| mgl:main-17 | 2 | 0 | none | 808 |
| mgl:main-18 | 2 | 0 | none | 705 |
| mgl:main-19 | 2 | 0 | none | 470 |
| mgl:main-20 | 2 | 0 | none | 439 |
| mgl:main-21 | 2 | 0 | none | 370 |
| mgl:main-22 | 2 | 0 | none | 532 |
| mgl:main-23 | 2 | 0 | none | 264 |
| mgl:main-24 | 2 | 0 | none | 245 |
| created | 1 | 0 | none | 161 |

29 of 29 give exit 0 and no history finding.

The existing checks that assert `verifyGraph(true).ok()`, the same call the new check makes, pass in this build (8 of 8:
core.workspace_{branch_creation, candidate_promotion, history_integration, named_versions, persistent_undo, revision_graph,
revision_restore, selective_merge}_standalone). So their songs, with branches, merges, undo, named versions and promotions,
give no history finding. The remark list stays empty: no finding on a song that opens and saves today (FR-005, SC-002).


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
