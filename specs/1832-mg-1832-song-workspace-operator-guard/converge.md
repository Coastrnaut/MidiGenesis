# Converge (first look by the group-2 builder; the converge that counts is the lead's named reader, 5b)

Date 2026-12-24. Commit: the group-2 branch after 79590acdb1 (feat/group-2-song-folder). Outcome: first look, no code gap;
the product already behaved (T001); the feature adds the second-machine round trip and the missing/zero manifest tests.

Entry points: `midigenesis_ws export DIR --out FILE.mgarchive` (src/cli_ws/ws_cli.cpp:216 usage, :724 cmdExport) and
`midigenesis_ws restore FILE.mgarchive --into NEWDIR` (:933 cmdRestore, :958 importArchiveAsNewWorkspace) ->
src/workspace/archive_import.cpp:176 importArchiveAsNewWorkspace, :190 readArchiveManifest (:149; range check :158),
:205 inspectArchive -> src/workspace/archive.cpp:183-194 manifest parse (missing schemaVersion "is incomplete", below 1
"has an invalid schema version"), :308 the manifest must describe its snapshot (workspace id and schema version).

| Item | Code | Registered test (`ctest -N`, labels) |
|---|---|---|
| FR-001 every branch restored with no access to the source | archive_import.cpp:176-205 | workspace.archive_cross_machine_roundtrip (crossMachineRoundtrip; tier_gate) |
| FR-002 manifest carries the schema version; missing or out of range refused | archive.cpp:183, :192-193; archive_import.cpp:158 | workspace.archive_cross_machine_roundtrip (missingSchemaVersionRefused) |
| FR-003 imported schema equals the manifest's | archive.cpp:308 | same (crossMachineRoundtrip) |
| FR-004 archive and source unchanged, no network | read-only reads of the archive | same (fingerprint before and after); cli.group2_song_folder_e2e step 3 |
| SC-001 2 of 2 branch heads equal | | crossMachineRoundtrip |
| SC-002 2 of 2 planted manifests refused, 0 folders | | missingSchemaVersionRefused |
| SC-003 archive fingerprint unchanged | | crossMachineRoundtrip; cli.group2_song_folder_e2e |

Plants (spec-handover/MG-1832-plants-run-2026-12-24/):
- planted-1832-a-missing-default-1.patch: NOT red. A missing version read as 1 is still refused by archive.cpp:308 (the snapshot
  is at schema 12), so the plant is masked by a second guard, not caught by the check it was written for.
- planted-1832-d-range-accepts-0.patch: NOT red, for the same reason (0 differs from the snapshot's 12).
- planted-1832-a-missing-default-current-g2.patch (2026-12-24): a missing version read as this program's own version passes
  :308; it turned workspace.archive_cross_machine_roundtrip and test_workspace_archive_import red.
So the zero case has no single-line fault the test can show: two guards refuse it. Said here, not hidden.

Acceptance (research template):

```
PATH   command: midigenesis_ws export SONG --out song.mgarchive; copy the file alone to another folder;
       midigenesis_ws restore other/song.mgarchive --into other/song
INPUT  a song with two branches; and the same archive with schemaVersion removed, or set to 0
SEES   exit 0 and a new song; for the planted manifests a refusal ws.archive.manifest
STORED the new song with both branch heads equal to the source's; for the refusals no folder
KILL   n/a in this feature (restore builds in a staging folder; MG-1644)
NOT    the planted default-to-current manifest: accepted (red)
TEST   workspace.archive_cross_machine_roundtrip (gate tier) calls importArchiveAsNewWorkspace, not the command; the
       command path of the round trip is cli.group2_song_folder_e2e step 3 (gate tier, the binary)
```
