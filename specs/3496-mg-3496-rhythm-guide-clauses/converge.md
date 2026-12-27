# Converge: MG-3496 (2026-12-24)

Code read at 92af56082b (feat/group-5-midi-export). This is the first look by the group 5 agent (step 5); the counting
converge is another agent's. Test results: C:/GIT/MidiGenesis-tmp/group-logs/g5/t2.log (the seven
core.rhythm_guide_clauses_* parts, core.rhythm_guide and cli.beat_feel all Passed). No planted fault of this id is in
plants-results.txt. Outcome: gaps listed (AC-3 has no product route, T008; the owner's final run, T009, has not happened).

Entry points: `midigenesis beat-feel` is dispatched at src/cli/main.cpp:3946 to cmdBeatFeel (:1978), which calls
gen::applyBeatFeel (:2015) and gen::swingRegions (:2033) and writes through saveAny (:1963). `midigenesis bass-lag` is
dispatched at :3947 to cmdBassLag (:2065), which calls gen::measureBassLag (:2081). `generate --kick-bass --bass-budget N`
goes cmdGenerate (:728, dispatched :3921) -> requestFrom (:449; flags read at :545-556) -> gen::composeSong (:753) ->
guidedBass with the budget (src/generators/song.cpp:1049) -> the budget cut (src/generators/textures/rhythm_guide.cpp:99-101)
-> report lines (song.cpp:1057-1063), printed by main.cpp:765-768. Core functions: applyBeatFeel rhythm_guide.cpp:465,
mergeScoped :506, swingRegions :545, measureBassLag :578.

Tests: core.rhythm_guide_clauses_{delay,budget,merge,apart,regions,lag,package} (tests/rhythm_guide.cmake:16-19, one
program, tests/core_standalone/rhythm_guide_clauses_check.cpp); cli.beat_feel (tests/cli/CMakeLists.txt:963-966, script
tests/cli/beat_feel.cmake, which runs the real binary); core.rhythm_guide (tests/rhythm_guide.cmake:8). All are tier_gate.

| Item | Entry point (file:line) | Registered test, assertion (file:line) | Result |
|---|---|---|---|
| FR-001 / US1 AC-1 downbeats late by ms, only the lead's downbeats move | beat-feel --delay-beats 1 --delay-ms 30, main.cpp:1982-1990 -> :2015 -> rhythm_guide.cpp:465 | cli.beat_feel, beat_feel.cmake:55-69 (summary counts delays, drums/bass/piano unchanged, lead changed); core.rhythm_guide_clauses_delay, check.cpp:81, :104-112 (after a MIDI round trip each downbeat is 30 ms late, other notes unchanged) | met; the 30 ms amount and the MIDI read-back are checked in the core part only, the binary step writes .mgproj |
| FR-001 / US1 AC-2 (AC-4) delay and swing on disjoint notes | beat-feel --delay-beats 2 --swing R, main.cpp:1990 (only --swing with --regions is refused, :1981) | core.rhythm_guide_clauses_apart, check.cpp:197, :202-208 | met; no binary step combines --delay-beats and --swing |
| FR-002 / US2 AC-1 budget drops in order and names each kick by bar and beat | generate --kick-bass --bass-budget 4, path above | cli.beat_feel, beat_feel.cmake:96-99 (the "dropped the bass note on the kick at bar N beat N" line); core.rhythm_guide_clauses_budget, check.cpp:163-165 (non-accented first, then the latest accented) | met |
| FR-003 / US3 AC-1 (AC-3) scoped merge keeps the range | not reached: no CLI, MCP or window action calls mergeScoped (grep of src finds only rhythm_guide.cpp:506) | core.rhythm_guide_clauses_merge, check.cpp:179-187 (function only) | gap: no product route; T008 moved to feature rhythm-guide-scoped-merge-route (lead 2026-12-22) |
| FR-004 / US3 AC-2 (AC-5) each region done or not done with a reason | beat-feel --regions A-B:R, main.cpp:2019-2036, printed :2056-2060 | cli.beat_feel, beat_feel.cmake:72-77 (one line per region; the regex takes "done" or "not done"); core.rhythm_guide_clauses_regions, check.cpp:227-231 (reasons "overlaps region 1", "nothing to swing", "bad ratio") | met; the reasons are checked in the core part only |
| FR-005 / US3 AC-3 (AC-6) constant lag in ticks and ms | bass-lag FILE --bass B --drums D, main.cpp:2065-2093 | cli.beat_feel, beat_feel.cmake:89-92 ("constant lag: " line); core.rhythm_guide_clauses_lag, check.cpp:248-249 (24 ticks, 25 ms), :252 (varying offsets: none) | met |
| FR-006 reach and package keys written only when on | the three commands above; generate --project stores the request at main.cpp:827-829 through package.cpp:937, read back at :977 | core.rhythm_guide_clauses_package, check.cpp:267-274 (calls requestToJson directly); cli.beat_feel, beat_feel.cmake:128-131 (help names --kick-bass [--bass-budget N]) | met; no binary step reads kickBass back from a stored .mgproj |
| SC-001 named tests pass in the owner's final run | as above | all passed in group run t2.log | gap: the owner's final run has not happened; T009 open |
| SC-002 MG-1063 parity: no budget, no flag, same songs | generate without --kick-bass (song.cpp:1041 guard) | core.rhythm_guide (rhythm_guide.cmake:8, passed in t2.log); core.rhythm_guide_clauses_budget, check.cpp:155-157 (budget 0 gives the same notes) | met |
| Edges: delay over 60 ms or past the half beat, budget 0, range under 11, locked notes | rhythm_guide.cpp:467, :491, :50, :510 | delay check.cpp:118-120; budget :155-157, :168; merge :187; apart (locked note kept) :214-216 | met (core); refusal codes are not checked through the binary |
| Constitution: Qt-free core | rhythm_guide.cpp is in mg_core | tests link only mg_core (rhythm_guide.cmake:14) | met |

User-path blocks for the acceptances that store something:

```
PATH   command: midigenesis beat-feel SONG.mgproj --track lead --delay-beats 1 --delay-ms 30 --out OUT.mgproj
INPUT  tests/fixtures/musicxml/tempo_key_changes.mgproj
SEES   exit 0 and "beat_feel track=lead delayed=N ... other_tracks_unchanged=true" (main.cpp:2050-2052)
STORED OUT.mgproj (saveAny, main.cpp:1963-1966; a .mid goes through writeFileAtomic, :1970); the input is not changed
KILL   not tested; cli.group5_midi_export_e2e step 6 kills part-clip only, not beat-feel
NOT    --out naming the input is refused (main.cpp:1980); --swing with --regions, a bad number, an unknown track exit 2/2/5
TEST   cli.beat_feel (tier_gate), runs the binary (beat_feel.cmake:50-86)
```

```
PATH   command: midigenesis generate --preset pop --seed 4 --bars 16 --kick-bass --bass-budget 4 --out kb.mid [--project P.mgproj]
INPUT  the pop preset, 16 bars
SEES   "note: section ...: bass budget 4 dropped the bass note on the kick at bar N beat N" (main.cpp:765-768)
STORED kb.mid; with --project, the request with kickBass and kickBassBudget (main.cpp:827-829, package.cpp:937)
KILL   not tested; the group e2e does not run generate
NOT    --bass-budget without --kick-bass exits 5; --kick-bass with --drums-follow-bass or --drums-follow-parts exits 5
TEST   cli.beat_feel (tier_gate), beat_feel.cmake:95-127; the stored keys only in core.rhythm_guide_clauses_package
```

The checklist requirements.md of this id was not judged in this look.
