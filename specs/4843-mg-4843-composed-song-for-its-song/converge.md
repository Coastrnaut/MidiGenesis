# Converge: MG-4843, a composed song goes only into the song it was made for

Copied from outside readings; no result of the recorder's own. Each reader built none of this feature and ran nothing.

| Reading | Who, when | Read at | Verdict |
|---|---|---|---|
| closeout/g10-compose/MG-4843.md | outside reader, 2026-12-27 | 047640570a (full copy) | NOT READY, 0 blocking in the code, 3 formal points |
| closeout/judge-compose-repairs.md | outside reader, 2026-12-27 | 7fda87e47a (repairs 047640570a..7fda87e47a) | the small point of 4843 settled; still lacking: planted faults, logs named in the papers, the owner's yes for the texts |
| closeout/judge-g10-join.md, part 4 | outside reader, 2026-12-27 | the gate 10 join | the readings above confirmed again |
| closeout/judge-faults-34a.md | outside reader, 2026-12-27 | 69ac74aed6 | faults 1-4843-place-not-compared and 3-4843-opened-again-not-named caught by their expected text; boxes that may be ticked listed in its part 3 |

The builder's own paper on the repairs is closeout/g10-compose/repairs-1227.md (not an outside reading).

## Converge table (closeout/g10-compose/MG-4843.md, at 047640570a)

| FR | Code | Test | Verdict |
|---|---|---|---|
| 001, 002 place noted, compared at the end | mainwindow.cpp:1777-1797 `composePlace`, `otherPlaceText`; every Compose starts in `startComposeJob` (:1720; callers :1925, :2240, :2332) | anotherFolder, anotherProject, newSong, anotherBranch, anEdit | met |
| 003, 004 kept and named | `keepComposedSong` :1806; notifications.cpp:214 | the same, each reads its sentence | met |
| 005, 006 "Use the composed song", question for unsaved edits | `useComposedSong` :1944 asks `askBeforeOtherSong` when another song is open; asks again whether the same song is still kept | anotherProject (Cancel and Discard) | met |
| 007, 008 menu, classic layout | :1199, `showComposedSongAction` :1798 | classicLayout | met |
| 009 a running AI session | :1793 | composeEndsDuringARun (test_run_controls_stop_sends) | met |

Reader: 9 named tests and the whole program passed in the builder's final log. The first fault turns every case red; the session case is not covered by that fault, because the session check does not use the noted place. The second fault turns only sameSongOpenedAgain red.

Money and lost work (same reading): nothing found. The song that is not put in place is kept; for a Claude plan the paid answer is on disk as well (MG-4802). Known limit, stated in the text: the kept song is only in memory and goes with the studio.

## Later readings
- judge-compose-repairs.md: "FR-004 names the fifth happening": settled. The merge distance for T010 was still to be named (it is in the T010 line since).
- judge-faults-34a.md, part 3: kept-song.md CHK001-013 and the other 15 items of requirements.md (from the readings above); T010; T012 and T015 by the faults place-not-compared and place-never-asked; outcome box met (SC-001 to 003 by gate 10, MG-1807 run 20261227T200616Z at 69ac74aed6; SC-004 by the faults). Nothing stays open there.

## What stayed open
- The owner's yes for the texts listed at the end of closeout/g10-compose/MG-4843.md (mainwindow.cpp :1787-:1812, :1199, :1802-:1803, notifications.cpp:219-222 and the troubleshooting guide paragraph).
- Smaller points of the first reading: `undoToAVersionFromBeforeTheRestart` has no backlog.mg_4843 name and runs only with the whole program; judge-faults-34a.md: `unchanged_song` wasn't run with the faults.
- The ticks come after the gated commit 69ac74aed6, so the record waits for a later gate.
