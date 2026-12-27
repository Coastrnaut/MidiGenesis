# Converge record: MG-3004 (group 15 builder, first look; the converge that counts is run by another agent)

Date 2026-12-24. Commit: the group 15 branch tip named in the report (feat/group-15-evaluation). Outcome: built, MG-3004a
and MG-3004b both; checklist boxes left for an independent reader. Relatives cap 64 (research ruling for group 15).
Placement: the details live in a new module (include/midigenesis/analysis/motif_details.h, src/analysis/motif_details.cpp)
beside MG-1648's motif_discovery.h, which stays unchanged, so which figures count as motifs cannot move (FR-008). Without
sections `section` is JSON null (tasks T009; the spec's "none").

Entry point chain: `midigenesis_studio_core studio melody motifs` (catalog row src/cli/studio/studio_song_measure.cpp:215)
-> `cmdMelodyMotifs` studio_song_measure.cpp:82 -> start parsing :103 (`parseMotifStart`, motif_details.cpp:164) ->
`motifDetails` :107 (motif_details.cpp:185, `detailOf` :57) -> `addMotifDetailsJson` :110 (motif_details.cpp:236).

| Item | Code | Registered test (labels) | Status |
|------|------|--------------------------|--------|
| FR-001 first/last bar and loop_bars on places and relatives | motif_details.cpp `occurrenceAt` | analysis.motif_details_relatives (tier_gate), cli.studio_melody_motifs_details | met |
| FR-002 relatives: transposed, rhythm_changed, precedence, cap 64, never places | `detailOf` | analysis.motif_details_relatives | met |
| FR-003 a chosen start (track, BAR:BEAT, start_notes) | `parseMotifStart`, `motifDetails` chosen part; CLI params | analysis.motif_details_chosen, cli.studio_melody_motifs_details | met |
| FR-004 pickup and downbeat bar | `occurrenceAt` | analysis.motif_details_chosen | met |
| FR-005 refusals naming the cause (no note at BAR:BEAT, 4..8, notes left, drum part) | motif_details.cpp:185-200; CLI | analysis.motif_details_chosen, cli.studio_melody_motifs_details | met |
| FR-006 section, position, what differs | `occurrenceAt`, `occurrenceJson` | analysis.motif_details_occurrences | met |
| FR-007 static flag (motif, chosen, ostinato) | `detailOf`, ostinato loop | analysis.motif_details_occurrences | met |
| FR-008 existing fields and motif choice unchanged | module apart; additive keys | backlog.cap_0234.ac01_untagged_motif_found_ostinato_not, cli.studio_melody_motifs_shared (unchanged, green in test-b1.log), analysis.motif_details_relatives | met |
| FR-009 five planted wrong reports rejected | motif_details_check.cpp `planted` | analysis.motif_details_planted | met |
| FR-010 offline | no provider code | (by reading) | met |

```
PATH   command: midigenesis_studio_core studio melody motifs --input song.mgl --json [--params {"track":"0","start":"1:1","start_notes":"5"}]
INPUT  a two-section plan (Verse, Chorus) whose lead states a 5-note hook
SEES   exit 0; every place: loop_bars "A-B" = first_bar-last_bar, section Verse/Chorus by bar, position in that bar;
       relatives, relatives_truncated, static on every motif; with start: chosen {notes 5, first bar of the start}
STORED nothing (the song file's SHA-256 is unchanged)
KILL   not applicable: nothing is stored or sent
NOT    start without track and start "1:x" exit 2 studio.usage.params; a start on no note exit 2 studio.usage.start
TEST   cli.studio_melody_motifs_details (gate tier), runs the binary
```
Planted faults (MidiGenesis-tmp/spec-handover): planted-mg3004-transposed-relatives-dropped.patch,
planted-mg3004-chosen-start-ignored.patch, planted-mg3004-static-never-flagged.patch.
T003: the honesty entry g15-motif-details-check-mg3004 (a name pattern; mg_core_tests keeps its test-runners entry);
the user-path script has its own entry (g15-motif-details-mg3004). T015 interface index regenerated in the lists commit. checklists/details.md CHK018 still names the old cap 32 (left for the checklist reader).

## Rerun 2026-12-25 (speckit-converge, by the builder of the gate 6 fixes)

Logs in C:/GIT/MidiGenesis-tmp/g6-converge-1/. Each test is followed by the log line that shows it passed.

| Requirement | Code | Tests and log lines |
|---|---|---|
| FR-001, FR-002 | motif_details.cpp: occurrenceAt, detailOf | analysis.motif_details_relatives (t1.log:151), cli.studio_melody_motifs_details (t1.log:117) |
| FR-003, FR-004, FR-005; contract: chosen.start is BAR:BEAT text | motif_details.cpp: parseMotifStart, chosen part; studio_song_measure.cpp | analysis.motif_details_chosen (t1.log:155), cli.studio_melody_motifs_details (t1.log:117) |
| FR-006, FR-007 | motif_details.cpp: section, position, static | analysis.motif_details_occurrences (t1.log:156), analysis.motif_details_chosen (t1.log:155) |
| FR-008, SC-003 | additive keys | backlog.cap_0234.ac01_untagged_motif_found_ostinato_not (t1.log:162), cli.studio_melody_motifs_shared (t1.log:109) |
| FR-009, SC-002 | motif_details_check.cpp planted | analysis.motif_details_planted (t1.log:159) |
| SC-001 | as above | analysis.motif_details_relatives (t1.log:151), analysis.motif_details_occurrences (t1.log:156), analysis.motif_details_chosen (t1.log:155) |
| FR-010 | no provider code | (by reading) |
