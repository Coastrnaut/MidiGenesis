# Contract: role reading of a MIDI import (MG-4177)

Version names: `program_v1` (today, the default), `names_v2` (track names). See data-model.md for the rules.

## Order under `names_v2` (per song track with notes)

1. A song mark for its channel (MG-1532) gives the role; the name is not read, nothing is said.
2. Else, if the file track name says a role (data-model.md), and that role is drums or percussion on channel 10 and
   neither of them on any other channel: that role; the track joins `ImportReport.namedRoles`.
3. Else `inferRole(channel, program)` as today. If the name says drums or percussion (so the channel is not 10), the track
   joins `ImportReport.drumNamesOffChannel10`; its notes and channel stay. A drum role is valid on channel 10 only
   (`validateComposition`, score.drum_channel) and a workspace stores no song with errors, so the name may not give it.

Empty lanes (MG-3581) keep their own reading in both versions. With `program_v1`, or with `names_v2` and no name that
says a role, the song and the report are byte for byte today's (both lists empty).

`openSong` under `names_v2`: the bass-by-register step (MG-2234) does not pick a track in `namedRoles` or in
`drumNamesOffChannel10`.

## Studio window

`importMidiFileCommand` sets `OpenOptions.roleReading = names_v2`. When `namedRoles` is not empty the import message
ends with ` Roles from track names: <track> (<role>), <track> (<role>).` (song track names, role names as `roleName`).
When `drumNamesOffChannel10` is not empty it then says ` Named for drums but not on channel 10, so kept as melodic parts:
<track> (<role>, channel <n>), <track> (<role>, channel <n>). Notes and channels are unchanged.` (n from 1 to 16).
Otherwise the message is today's. The preview shows the same song. Nothing is stored about the reading.

## Readers and their reading (versioned list, AC-4)

Every reader below except the first reads with `program_v1`, the default; none of these passes a reading. A new reader of
recorded results keeps the default; a reader that wants `names_v2` names it and is added here.

| Reader (file:line at 4d1ab6e34c) | What it reads for | Reading |
|---|---|---|
| src/gui/mainwindow.cpp:2206 via importMidiFileCommand | the person's own import (File > Import MIDI, Develop idea) | **names_v2** |
| src/analysis/metrics_batch.cpp:70 | metrics of MIDI files (experiments, charts) | program_v1 |
| src/analysis/v4_target.cpp:262 | the v4 CHART target | program_v1 |
| src/mgl/chart_identity.cpp:1299 | chart identity | program_v1 |
| src/analysis/artifact_contract.cpp:45 | artifact contract checks | program_v1 |
| src/analysis/edit_operators.cpp:99 | damaging-edit operators (gameability check) | program_v1 |
| src/export/roundtrip_report.cpp:200, :283 | export round-trip report | program_v1 |
| src/cli/studio/studio_listen.cpp:227 | listening renders | program_v1 |
| src/cli/tension_rank_cli.cpp:71 | tension ranking | program_v1 |
| src/cli/adherence_cli.cpp:48 | adherence scores | program_v1 |
| src/cli/seam_preview_cli.cpp:37 | seam preview | program_v1 |
| src/cli/lanes_cli.cpp:294 | lanes | program_v1 |
| src/cli/main.cpp:948 (validate), :2110 (chart build), :2666 (--notes-from-midi), :2955 (chart lock selector) | CLI readers | program_v1 |
| src/cli/suggest.cpp:658 | suggestions from a reference | program_v1 |
| src/mgl/decompiler.cpp:560 | MIDI to MGL | program_v1 |
| src/mgl/occurrences.cpp:381 | occurrence matching | program_v1 |
| src/workspace/legacy_import.cpp:154 (studio input, midigenesis_ws import) | workspace import | program_v1 |
| src/orchestration/candidates/reimport_candidate.cpp:47 | candidate re-import (candidate records) | program_v1 |
| src/workspace/midi_reimport.cpp:50 | workspace re-import | program_v1 |
| tools/evidence/harmonise.cpp:223 | evidence: harmonise | program_v1 |
| tools/evidence/kit/recipes/recipe_decide.cpp:122 | evidence: recipe decisions | program_v1 |
| tools/evidence/musician/issue_report.cpp:66 | evidence: musician issue report | program_v1 |

Readers not listed call one of these (for example `exporter::loadScoreFile`, `readMidiBack`), except the chart import
(`midigenesis chart-import`, MCP `chart.import_midi`; src/mgl/chart_import.cpp), which reads the file itself and uses
neither reading.
