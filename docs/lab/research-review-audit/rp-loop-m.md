# Research loop group m: album layer, song structure, variation and regeneration (2026-12-22)

Fifteen items, one row each in `rp-loop-m.tsv`. Code was read on origin/main at about 39b9708eaf; nothing was built or run.
Results: 2 met, 4 covered, 3 needs-engineering, 5 needs-run, 1 not-worth-it.

**Main finding.** The album commands exist and are tested on planted cases. The largest fault is in the automatic album
loop: one song it may not change can stop all other repairs.

## Engineering tasks (no MG id found for any of them)

**ENG-1. Try the next fault when the first cannot be repaired (RP-432).** `src/composer/autonomous_album.cpp:570-575`
takes the first repairable fault on every pass. If it lies on a locked song, the pass is spent (`:596-607`). Patience is 1 by
default (`include/midigenesis/composer/autonomous_album.h:67`), so the run ends there and faults on unlocked songs are never
tried. More patience repeats the same fault. A repair that does not help leads to the same repeat, with a new seed.
Change: skip a fault that is locked or was already tried without success, and take the next; stop when none is left.
Test: song 1 locked with a foreign instrument, song 3 unlocked with a repairable fault; song 3 is repaired and the log names
song 1 as locked. Planted failure: the present first-fault rule. The present test locks songs only on one shared seam
(`tests/r6/autonomy/album/auto_album_locality_check.cpp:158-179`).
Also: the list of checks that must stay satisfied is filled once, after the first check (`:550`). A later pass may undo an
earlier repair. This is the documented design; adding repaired checks to the list needs a decision, not a bug fix.

**ENG-2. Show the harmonic signature result (RP-432, RP-613).** An album may declare a chord sequence that its songs share.
Only the automatic loop checks it (`src/composer/autonomous_album.cpp:228`). `studio album check`
(`src/cli/studio/studio_album_export.cpp:1054-1098`) says nothing about it, so a person cannot see that a song misses it.
Change: add a `signature` block per song, as information first; whether it may fail an album is a separate choice.
Test: a song without the sequence is named; an album that declares none says "not declared". Planted failure: the block is
left out and the album reads as if all was checked.

**ENG-3. One palette rule (RP-613).** `src/composer/album_metrics.cpp:634` flags a part with a foreign instrument even if it
has no notes; `studio_album_export.cpp:1028` skips silent parts. They also differ on percussion parts outside channel 10. The
loop can spend a pass on a part nobody hears.
Change: one shared rule that skips silent parts. Test: both routes agree on a silent foreign part, a percussion part and a
sounding foreign part. Planted failure: the old rule in one of the two.

**ENG-4. Do not say "clear" when nothing was compared (RP-613).** `src/analysis/album/album_duplicates.cpp:277` sets "clear"
whenever no flag was raised. Two drums-only or silent songs have nothing to compare, and the automatic loop counts the pair
as a satisfied check. Change: a third verdict, `not_compared`, that counts neither way. Test: a drums-only pair is
`not_compared`; a normal pair is unchanged. Planted failure: the drums-only pair reads "clear". MG-3035 (pending) asks for this
only in a lab report.

**ENG-5. Let a person use the exact limits for new bars (RP-516).** Pitch range, notes per bar, polyphony and busyness
(`include/midigenesis/generators/edit.h:38-43`, MG-1496 pass) have no caller outside `src/generators/edit.cpp` and its tests.
`studio part alternatives` (`src/cli/studio/studio_part.cpp:213`) also lacks the density, register and contour choices that the
studio dialog has. Change: flags for both sets, refused the way the library refuses. Test: `--low 48 --high 60` gives no note
outside; low above high is refused. Planted failure: the flag is accepted and ignored.

**Already has an id, worth doing early: MG-2270 AC-2.** `studio album check` fails an album on the built-in arc even if the
person never chose one (`src/composer/album.cpp:431`, `studio_album_export.cpp:1067`).

**Finished parts without a route.** Album hook links (MG-1879) are computed but not shown (`src/composer/album_stage.cpp:244`
uses the hooks only). The shared-bible arm (`src/composer/album_bible_arm.cpp:109`, MG-1235 pending) has only a test caller.

**Guide.** `docs/mgl/README.md:246` says `VARIATION` is "recorded only"; `src/mgl/compiler.cpp:812` applies it.

## Runs (offline, 0 USD; check each flag with `--help` first)

**P-M1. False alarms on unrelated songs (RP-539, RP-581, RP-642).** Input: `tests/fixtures/r6/main/songs/main-05` to
`main-24`; `main-01` to `main-04` are left out because they set the thresholds. Five albums of four songs in file order, 30
pairs. Per album: `studio album create --file` with the empty-bible album of `tests/cli/studio_album_links.cmake`, four times
`studio album add-track --mgl FILE --id ID`, then `studio album links --json` and `studio album duplicates --controls --json`.
Report: albums with verdict `above_chance` out of 5; flagged pairs out of 30 with a 95% Wilson interval; missed copies per kind.
Pass rule: every transposed and time-scaled copy is caught, and at most 1 of 30 pairs is flagged. Read every flagged pair by
hand: these songs were written for one project and may share figures. The mode-change miss rate has no pass rule.

**P-M2. The 14 planted albums (RP-220).** First write a dated deviation 003: fixtures are those of MG-3824, the key part of A4
is `not_run` (no FX-A4-F2), H1 is `not_run` (E32 gave no threshold of record). Then run
`ctest -R "backlog.mg_3824.ac01"` once and `studio album stage --out` on each case for A1 to A6. Pass rule: each of the 12
labels as declared, and the broken place named. Any other result is reported, not repaired.

**P-M3. Do the kinds of variant differ (RP-628).** Input: `main-05` to `main-24`, the lead part, bars 0-4.
`studio part alternatives --n 5 --seed 20261203 --dry-run --json`, with and without `--context`. If the dry run does not return
notes, run on a copy without `--dry-run`. Per version: share of notes kept, onsets kept, pitch classes kept, and identical
versions. Pass rule: no two identical versions in at least 18 of 20 songs, and no note changed outside the bars.
The result says nothing about how the versions sound.

## Papers

Nothing wrong was found in the places read: `manuscript.md` 1129, 1138, 1190-1196, 1333-1339, 1430 and
`technical-report.md` 668, 1521-1522, 1565-1570. They describe the frozen build. The later `studio album links` command does
not make E31 estimable after the fact.

## Not checked

- Nothing was run, so no test is confirmed green here; "pass" is the ledger's state.
- The ledger still says pending for MG-1234, MG-1235, MG-2704, MG-2825 and MG-3008, whose code is on main. Not every clause was
  compared.
- The studio windows were read for the album and regeneration parts only.

**Ledger search words:** album, album loop, structureness, self-similarity, human reference, harmonix, role tools, tools off,
alternatives, draft palette, keep rhythm, same harmony, grammar-constrained, plan sensitivity, between plans, seed variance,
locked, patience, first fault, repair target, order profile, signature, not compared, silent song, drums-only, infill,
register with regenerate, soundfont.
