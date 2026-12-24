# Which research items that "wait for engineering" are no longer waiting? (R128, 2026-12-23)

**Answer.** Of the 156 items, 8 can be closed now, each with a stated limit; 2 more need a decision by research (RP-518, RP-748). The state of the named ids
is a poor guide: only 2 items have all their ids passed, and one of those two is not finished.

| Group by the state of the named ids on main | Items |
|---|---|
| all passed | 2 (RP-425, RP-555) |
| some passed | 85 |
| none passed | 68 |
| no id at all | 1 (RP-394) |

- Read from the research ledger alone, 64 items seem to have no id. For 63 of them the ids stand in the `rp-loop-*.tsv` tables of this folder or in the engineering ledger.
- An id named near an item is not always needed by it, so "some passed" and "none passed" are too high rather than too low.
- "Pending" often means "not recorded": 52 of the 359 open ids are named both in code and in a test of this build, and they touch 44 items. In 7
  items (RP-295, 323, 447, 448, 482, 581, 591) that holds for every open id. A name in the code does not show that the work is complete.

State read: engineering's ledger at main dbccf0228a; code and programs of gate 1, 336579c95f (4,756 of 4,764 tests passed, 8 skipped).
"Saw" is a run of those programs on a made-up song of 12 bars and 3 parts, unless it says "read" or "gate test".

## Items that can be closed (proposals; no ledger was changed)

**Decided by the lead, 2026-12-23:** closed are RP-221, 447, 448, 555 (into RP-530), 581 and 680. RP-480 stays open because its acceptance asks for long paths, RP-682
because the rock-section case has neither a test nor an id. RP-518 is narrowed; RP-748 stays open for the overlaps. I repeated RP-221, 447 and 448 on 336579c95f.

| Item and ask | What I saw | Not tested |
|---|---|---|
| **RP-221** Twelve symbolic checks, each with a planted pass and a planted fail | Research's own planted files run again: 12 of 12 checks give the right answer on both. The two that had no command now report a tempo change inside a bar and a track on two channels. The missed overlap across two tracks is now found. | A note that rings less than a bar past the end is still not named; the program allows that on purpose |
| **RP-447** Export losses are listed with counts | Planted two key changes in one bar, a doubled pitch and an overlap. The package report counts key_change 1, same_pitch_overlap 6, overlap_truncated 2 and names bar or tick. `studio export` of one MIDI or MusicXML file lists the same losses with `--export-report`. | A dropped tempo change (gate test cap_0178.ac03 only) |
| **RP-448** A refined song can be committed over the tool server | `evolve.refine_keep`, then `song.propose` with the candidate id, then promotion as the person: all 66 notes of the part equal the candidate, the other two parts unchanged. Unknown id and wrong hash refused. | Stale and locked cases (gate test mcp.propose_candidate) |
| **RP-480** Edits stay in scope, are all-or-nothing, and archives restore | A section lock refused every note, tempo, key, volume and MIDI-import change inside it, with the song unchanged; edits elsewhere passed. A late proposal was refused or merged by rule. Archive restored with equal score hash, locks and 7 of 7 versions. | Studio window, second machine, a crash of my own. Package export fails from 180 characters of folder path (MG-2823) |
| **RP-555** No resend on any path | Read: `src/ai/ai.cpp:315-347` asks again only after an invalid reply arrived. Gate test r8_297.ac01 passed. Same question as RP-530, which is done. | The share of work left incomplete was never measured |
| **RP-581** Album duplicate check: error rates and threshold | The rates are in `rp581-rp642-rp539-album-errors.md`: 45 of 276 unrelated pairs flagged, 37 falsely; copies found 20 of 20 (whole song), 17 of 20 (8 bars), 13 of 20 (other mode). No contour threshold removes the false flags. Read: contour-only pairs now get `worth_a_look` (`album_duplicates.cpp:343`). | The new hint on those 276 pairs. My own album did not show it: its songs share one rhythm, so all 15 pairs were flagged for rhythm |
| **RP-680** Falsifiers for export, restore, rebuild | Gate tests passed: cap_0178.ac03 and ac04, cap_0543.ac03, r8_372.ac01-05, r7_cleanroom, r6_cleanroom_planted_diff. Own run: archive restore as in RP-480. | A changed metric definition is not named in a rebuild: MG-3296 AC-2, open |
| **RP-682** Falsifiers for metric validity | Gate tests passed: archive_near_copies, theme_check, groove_baseline, mgl_tension_cadence, r6_album_arc_shuffle. The mapping is in `rp-loop-*.tsv`. | None run by me. Chance rate of a contour: MG-1886, open. No fixture for "a rock section without a cadence is not flagged" |

Closing texts:

- RP-221: "2026-12-23: Met on 336579c95f. All 12 checks pass their planted pass and fail their planted fail, with the files and the list fixed on 2026-12-22. Evidence: rp221-rp729-checks-and-seeds.md and waiting-for-engineering-1223.md."
- RP-447: "2026-12-23: Met on 336579c95f. Planted key changes, doubled pitches and overlaps are listed with counts in the package report, and for a single file with --export-report. Without that option a single-file export does not name them. Evidence: waiting-for-engineering-1223.md."
- RP-448: "2026-12-23: Met on 336579c95f. A song refined over the tool server was proposed by its candidate id and promoted with equal notes. MG-3953 is on main and still has to be recorded. Evidence: waiting-for-engineering-1223.md."
- RP-480: "2026-12-23: Met on 336579c95f for scope, all-or-nothing edits and archive restore, by command line. Long folder paths stay with MG-2823; window and second machine not tested. Evidence: waiting-for-engineering-1223.md."
- RP-555: "2026-12-23: Closed into RP-530. The plan request asks again only after an invalid reply. The share of work left incomplete was not measured. Evidence: waiting-for-engineering-1223.md."
- RP-581: "2026-12-23: Rates reported. No threshold separates copies from unrelated songs by contour, so such pairs are shown as a hint (MG-4196, on main, not recorded). Thresholds stay provisional. Evidence: rp581-rp642-rp539-album-errors.md and waiting-for-engineering-1223.md."
- RP-680: "2026-12-23: Each falsifier is mapped and passed on 336579c95f, except a changed metric definition, which is MG-3296 AC-2. Evidence: waiting-for-engineering-1223.md."
- RP-682: "2026-12-23: Falsifiers mapped; five tests passed on 336579c95f; the chance rate of a contour is MG-1886. The rock-section case has no fixture and is dropped. Evidence: waiting-for-engineering-1223.md." (Dropping it is research's decision.)

**RP-518, narrow it.** The rate it asks for exists (`rp543-rp213-stale-edits-and-relations.md`): 354 of 354 late single edits refused by design, 193 of
312 pairs merged. Two of the three faults found there are gone on this build. Left: how much paid output is thrown away. That needs model calls.

**RP-748, decide.** With `--song-marks` a MIDI file brought back sections, energy, tension, chords, roles and all notes unchanged; without it chords, energy and
tension are lost. If opt-in is enough, the rest (wrong rests and triplets in MusicXML, MG-4003 and MG-4004) already stands in RP-522 and RP-748 can close.

## Items that look finished and are not

- **RP-425** (all ids passed): refusing made-up rows marked as real is MG-2094 and the provider probe is MG-1361, both pending; its entry names neither.
- **RP-434** (read): a call refused before it was sent still gets a time (`src/ai/consent/audit.cpp:470`), so it counts as a very fast call. MG-3995.
- **RP-482** (tool built): the packet levels by RMS and only logs BS.1770 loudness (`src/cli/studio/studio_listen.cpp:6`); the item asks for a BS.1770 match.
- **RP-591** (checks built): the gate runs them on planted cases only (`tests/repo_check/batches/mg-2149.cmake:2`). I found no rule for one work under two keys across claims.
- **RP-295, RP-323**: document moves; the live document count (MG-1126) is not registered as a test. Read in the ledger only.

## Asks without an id: these can get lost

RP-394 is the only item with no id. It is a list of papers known by title only, so it needs reading by research, not engineering.
In the items below one part has no id; the other parts have one. Lines are of 336579c95f.

| Item | Part without an id | Still real? |
|---|---|---|
| RP-721 | Engines carry a style tag | Yes: `StrategyInfo` has no such field, `include/midigenesis/generators/math.h:26`; MG-2148 does not ask for it |
| RP-507 | Role commitments are checked on each proposal | Yes: `checkRoleCommitments`, `src/orchestration/role_commitments.cpp:87`, is called only by its test, though MG-3055 passed |
| RP-507 | Do later roles inherit a planted wrong fact? | Yes, not measured; needs model calls |
| RP-744 | A guard refuses the overlap score as a target | Yes: `src/evolution/diversity_search.cpp:278` only reports it; nothing refuses it. Add a line to MG-2634 |
| RP-536 | Theme type read back from the notes; fills compared with a plain copy | Yes: fills always use one engine, `src/arrange/section_fill.cpp:14` |
| RP-515 | A musician adds a check of their own | Yes by the earlier table; I found no line that shows it |
| RP-621 | Reharmonisations rated for interest | Needs listeners; advice: drop |
| RP-555, RP-518 | Work left incomplete; paid output thrown away | Yes, not measured; needs model calls |
| RP-682 | Rock section without a cadence | Yes, no fixture found |

## For engineering

- MG-2272 is pending, but tempo and controller changes in locked bars (AC-2, AC-4) are already refused. AC-3 was not tested.
- Built and passing, not recorded: MG-3920, MG-3953, MG-4196. Recording them would shorten this list.
- `package` export into a folder path of 180 characters or more ends with "cannot create staging directory" (exit 6), which does not say that the path is too long.

## Limits

- The 85 and 68 items were sorted by id. I compared about 25 with their acceptance and ran the program for 7; the others may hold more closable items, first the 44 above.
- By mistake I once started `midigenesis_studio.exe` without the offscreen setting; its window opened on the real user profile and I ended that process. No file in
  the profile folders changed; the registry was not checked.
- Work tables and scripts: `C:/GIT/MidiGenesis-tmp/research-r/R128/` (`R128-groups-final.tsv`, `R128-builtids.json`).
