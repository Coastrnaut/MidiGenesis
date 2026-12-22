# Runs: RP-545 (does every saved version read back?) and RP-457 (what does it cost to keep them?)

Protocols: P1 of `rp-loop-k.md` and P3 of `rp-loop-d.md`, changed as listed below. Offline, 0 USD, no model or network
call. Exploratory: no registered entry and no claim changes. This part was written before the first result (2026-12-22,
14:35 EST).

**Program.** `midigenesis_ws.exe` of source 49b6103a98 (drop `build-proto-49b6103a98`), sha256
`1a3d326e3ffb7dc714c8d22cf00f4e20b89ed0f14ea1d7e3e70cd98079c1abea`. The copies match the SHA256SUMS of the drop. One
program at a time, 120 s limit each, no batch while the QUIET file exists.

**Inputs.** The 24 plans `tests/fixtures/r6/main/songs/main-NN.mgl` and the committed album `tests/fixtures/album/`
(`album.json` and 4 plans). Their hash list `inputs.sha256` has sha256
`6b2cbaccdec057d5040596aa4db2670a7b2b463a20ec5bbda763bc480526290c`. The 24 plans are the same as in
`rp522-rp629-rp357-runs.md`.

**Work folder.** `C:/GIT/MidiGenesis-tmp/research-r/runs-5/` (scripts, song folders, one line per program start). A "version" is one row of the
`revisions` table: a saved state of the song with its own id. A new song folder starts with an empty version 1.

## A. RP-545: every version of every song reads back

**Songs, made by us.** Each plan is imported with seed 1. The 12 songs with an odd number get 24 more commits, in turn on
`main` and on a second branch `alt`. Each branch goes three times through four steps:
1. transpose one part (`studio edit apply`), by 1 semitone on `main` and 2 on `alt`;
2. on `main` a new part for bars 1 to 4 (`studio part alternatives`, then `studio proposals accept`); on `alt` new
   velocities for up to 512 notes of one part;
3. a new tempo (`studio plan apply --replace` with a changed TEMPO line);
4. go back to the version two steps earlier (`studio revision restore`).

Each new part also leaves its proposal as a version on a branch of its own. So such a song has 2 + 24 + 3 = 29 versions. The other 12
songs have 2. The album is one song folder with one branch per track.

**Commands per song.** `health SONG`; `backup SONG --into B`; `restore B --into R`; `info` and `history --branch ID
--limit 1000` for each branch; then for each version `export --revision ID --format json` from SONG and from R.

**A version passes** when all of this holds:
- both exports succeed and their bytes are equal;
- our own hash of those bytes equals the hash stored in the database of SONG, and the one stored in R;
- both exports report that same hash;
- the exported bytes equal the stored bytes, read from the database without the product.

Our own hash is written in Python from the rule in `src/workspace/content_hash.cpp:22`: SHA-256 of the text
`mgblob1 score <size>`, one zero byte, then the bytes. It never uses the program's output as its answer. The stored hashes and
bytes are read with Python's SQLite library.

**Pass rule for the item.** `health` finds no problem in any song, the listed versions are exactly the stored ones, R has
the same version ids, and every version passes. One failure is a fail and is reported by its id. Beside it we
count all stored objects (scores, plans, locks, envelopes) whose own hash is right.

**Planted failure.** In an extra copy of every song, one digit inside the stored score of one version (drawn with seed 545) is
raised by one. The size does not change. `backup` must refuse, leave no backup, and name the damaged object. "Name" means that the
message holds its hash; whether it also gives the version id is reported apart. `health` and `export` of that version are
run too. In an extra copy of the backup the same digit is changed and `restore` must refuse. If our own hash misses the
change, the whole check is void.

**What the answer can be.** Pass; or fail with ids. It covers this build, these song sizes and a machine without power
cuts. It says nothing about faults while a version is being written.

## B. RP-457: the cost of keeping versions

**Songs.** Three made-up songs of 1,000, 10,000 and 50,000 notes: 4 tracks of eighth notes from a C major scale, drawn with
seed 457, written as a MIDI file and imported. Then 199 one-note velocity edits (`studio edit apply`), drawn with seed 1.
Here the import counts as version 1, so the last edit makes version 200. The empty version is not counted.

**Size.** Bytes of the closed song folder and of its database file at 1, 2, 11, 50, 100 and 200 versions, and the sum of the
stored scores. Reported: bytes per added version, and its ratio to one full copy of the score (the JSON export).
From part A: the same number for the 12 songs with a history, whose edits are more like real ones.

**Time.** At 1, 50 and 200 versions, the median of 5 for: `info` (opens the folder), `studio snapshot` (opens it and reads the
newest version), `health` (checks every stored object) and `--version` (program start only, as the baseline). The
processor load of the whole machine is read before and after. A gate and builds run on this machine, so times are
descriptive only.

**No pass limit.** Control: the second run gives the same list of stored score hashes, and `health` finds no problem in
200 versions.

## Checks for both

Everything is built and run a second time in new folders. Version ids hold the time and must differ. The score hashes in order, the results
and the counts must be the same. A difference voids the result until it is explained.

## Changes to the older protocols, made before any result

1. The songs are not named by the Music session. We make the folders ourselves, as the brief says. They are therefore
   fixtures with scripted edits, not songs somebody worked on.
2. P1 passed on the hash that the export reports. We compare with the stored hash and the stored bytes as well.
3. P1 planted one fault. We plant one in every song and also damage one backup per song.
4. `studio part alternatives` works on `main` only. A proposal from it is refused as long as a plan is attached
   (`plan_not_merged`), so the step comes after a transposition, which detaches the plan. Both were seen on a made-up plan.
5. P3 asked for 200 edits and sizes after 0, 1, 10, 50, 100 and 200 edits. We stop at 200 versions (199 edits), because the
   brief asks for times at 1, 50 and 200 versions.
6. The edits of B change a velocity, not a pitch, so that no edit can collide with a neighbour note.

**Seen before the run, on made-up input only:** a planted plan with 29 versions, a planted album and a song of 200 notes went
through all scripts. The refusal of `backup` gives the hash of the object but not the version.

**Scripts** (in `scripts/` of the work folder), tried on made-up input only. sha256:
`build.py` `9e17464eaf6a6fb6a291048cdc2d6592d67dc5688c441c928ffd85cc3e53a08a`
`check.py` `ddbf7ba72c83573c7cab5e741fef69812bc075d874c873646e1aca94abeaa35b`
`common.py` `7172e49f527e5751924820b64011fc1081b8422368a4a7112112aee3b74cc734`
`grow.py` `847f73246ae0c8a060b9640d768d3874f9639242fad69ddf9ba35fa03d19930c`
`summary.py` `e079b86e757e63baa2125aa67ccaa0d996fd4f474c98ba6a375cf248882adba4`

A made-up difference between two runs (one score size changed by 1) was reported by `summary.py`.

## Results

### A. RP-545: pass, in both runs

2026-12-22, 14:43 to 14:56 EST. The numbers below are the same in the second run, which built all folders anew.

- **Versions.** 377 of 377 versions in 25 song folders passed every check (12 songs with 29, 12 with 2, the album with 5).
  25 of them are the empty first version. The 377 versions hold 281 different scores. Going back to an older version
  stores no new score.
- **Exact 95% interval for the share that fails:** 0% to 0.97%, if versions were independent. They are not, because they come from
  25 songs; per song it is 0 of 25, 0% to 13.7%. This describes our fixtures, not songs in use.
- **Edits behind them:** 72 transpositions, 36 new parts, 36 velocity edits, 72 tempo changes and 72 restores, on two
  branches. The scores are 325 to 170,279 bytes long.
- **Lists.** `history` over all branches named exactly the stored versions in 25 of 25 folders. The restored song had the
  same version ids in 25 of 25. `health` found no problem.
- **All stored objects.** Our own hash was right for 760 of 760 objects (scores, plans, locks, constraints, envelopes).
- **Planted faults.** `backup`, `health` and `export` of the damaged version each refused in 25 of 25 songs (exit code 5) and
  gave the hash of the damaged object. `restore` refused the damaged backup in 25 of 25, saying only that the copy does not
  match its recorded hash. No refused command left a backup, song or export behind. Our own hash saw the change in 25 of 25.

**What a person gets to see.** The message holds a 64-character hash. It does not say which version, branch or date is damaged.
The rule counts the hash as a name, so this is a pass, but it is little help for choosing a version that is still good.

### B. RP-457

2026-12-22, about 14:57 to 16:10 EST. All sizes and all stored score hashes are the same in both runs. Sizes are those of the
database file. The folder adds a lock file of 203 bytes and, after some reads, two side files (32 KB together).

**Every changed version is kept as one full copy of the score.** Nothing is shared between two versions that differ in one note.

| Song | One score | 1 version | 2 | 11 | 50 | 100 | 200 versions | Bytes per added version | In copies |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| 1,000 notes | 33,994 | 471,040 | 512,000 | 847,872 | 2,306,048 | 4,239,360 | 8,007,680 | 37,872 | 1.11 |
| 10,000 notes | 349,755 | 786,432 | 1,142,784 | 4,337,664 | 18,173,952 | 35,979,264 | 71,491,584 | 355,302 | 1.02 |
| 50,000 notes | 1,829,295 | 2,269,184 | 4,100,096 | 20,615,168 | 92,160,000 | 183,955,456 | 367,431,680 | 1,834,987 | 1.00 |

- An empty song folder starts at about 0.45 MB. A small song pays up to 11% on top for page rounding and the version's own record.
- **The 12 songs with a history** (part A; 27 added versions each): 15,625 to 51,579 bytes per added version, median 39,064.
  That is 0.85 to 1.07 copies of the song's middle-sized score. It can be below 1 because 6 of the 27 are restores,
  which store no new score.
- **Per note:** the stored score takes 34 to 37 bytes per note in the made-up songs and 38 to 50 in the 24 plans (median 40).

**Time in seconds, median of 5, first run / second run.** The whole machine was at 98 to 100% processor load in
17 of 18 pairs of readings (once 82% before), so these are descriptive and no speed claim.

| Song | Versions | Program start only | `info` | `studio snapshot` | `health` |
| --- | --- | --- | --- | --- | --- |
| 1,000 notes | 1 | 0.23 / 0.13 | 0.09 / 0.14 | 0.10 / 0.24 | 0.18 / 0.23 |
| 1,000 notes | 50 | 0.12 / 0.12 | 0.31 / 0.17 | 0.26 / 0.10 | 0.38 / 0.14 |
| 1,000 notes | 200 | 0.23 / 0.04 | 0.45 / 0.07 | 0.31 / 0.10 | 0.49 / 0.19 |
| 10,000 notes | 1 | 0.29 / 0.22 | 0.37 / 0.32 | 0.39 / 0.73 | 0.31 / 0.51 |
| 10,000 notes | 50 | 0.18 / 0.30 | 0.25 / 0.34 | 0.59 / 0.32 | 0.86 / 0.78 |
| 10,000 notes | 200 | 0.18 / 0.25 | 0.36 / 0.52 | 0.43 / 0.46 | 1.35 / 1.84 |
| 50,000 notes | 1 | 0.54 / 0.20 | 0.57 / 0.54 | 0.68 / 0.58 | 0.58 / 0.45 |
| 50,000 notes | 50 | 0.36 / 0.67 | 0.55 / 0.82 | 0.66 / 0.90 | 3.38 / 2.44 |
| 50,000 notes | 200 | 0.27 / 0.12 | 0.68 / 0.50 | 0.82 / 0.62 | 8.15 / 4.95 |

- Opening a song and reading its newest version hardly depends on the number of versions here; the differences are as large as
  those of the program start alone.
- `health` reads and hashes every stored object, so its time grows with the whole history.

**Not planned: saving gets slower as the history grows.** Median time of the first 20 and the last 20 of 199 one-note edits,
first run / second run: 1,000 notes 0.26 to 0.47 s / 0.32 to 0.75 s; 10,000 notes 0.88 to 1.63 / 1.0 to 2.2; 50,000 notes 2.3 to
9.6 / 2.5 to 7.3. The likely cause, from reading the code: before each write the command line runs the full integrity check
over all stored objects (`src/cli_ws/studio_host.cpp:172`, `src/cli_ws/ws_cli.cpp:893`, `src/workspace_qt/sqlite_store.cpp:2146`).

**Not planned: compression.** With zlib level 6, each score alone, the stored scores of the 12 songs would shrink to 20% of
their size (10,319,633 to 2,090,604 bytes); one score of 1,000 notes to 24%, one of 10,000 to 22%. This is
an estimate for MG-2185 AC-2, made outside the product.

## Found on the way: a new part for a song with a plan cannot be accepted

`studio part alternatives` stores its proposal, but `studio proposals accept` then refuses it (exit 7, `ws.merge.conflicts`,
reason `plan_not_merged`), although nothing else in the song has changed. Tried twice, on one made-up plan. By the code it holds
for every song whose plan is still attached, so for every song just imported from a plan.

    midigenesis_ws studio part alternatives --project DIR --track 1 --start-bar 0 --end-bar 4 --n 1 --seed 5 --base-revision HEAD --json
    midigenesis_ws studio proposals accept PROPOSAL --project DIR --base HEAD --json

- Cause, from reading the code: the plan state of the candidate differs, which counts as a plan conflict
  (`src/workspace/selective_merge.cpp:829`). The only answer offered is "keep the current one"
  (`src/workspace/merge_conflicts.cpp:115`), so the person has nothing to decide.
- Way round, tried twice: `midigenesis_ws merge DIR --from part-2 --into main --answers plan:plan=keep_current --base TOKEN
  --apply`. The merge is applied, but the proposal stays listed as "staged".
- The test we found for this command (`tests/cli/studio/part/context_section_cli.cmake`) never accepts a proposal. No ledger entry
  holds the words `plan_not_merged` or "part alternatives"; other wordings were not searched.

## Sentences in the papers

By word search (backup, stored version, full copy, storage, integrity, SQLite, E08 and others) no sentence in
`docs/lab/paper/manuscript.md` or `technical-report.md` contradicts these results. Neither paper says what a version costs.

## Not checked

- Songs that a person or a model worked on over days; the histories here are scripted. Nothing was listened to.
- Damage other than one changed digit in a stored score, and a power cut or full disk while saving.
- Whether the studio window also runs the full check before each save, and how long it takes to open a song.
- Version 1 of each folder is empty. It counts in part A, so 352 of the 377 versions hold music.

**Script change after the start.** At 15:03 EST one line of `grow.py` was corrected: a counter kept the value of the song before it, which
could have ended the largest song too early. It had not done so. New sha256
`f0ccf8398d0243c50ebdd09df0cf4df26499d2ba459745675e40907757bf093b`. No rule changed. The compression estimate is
`extra_zlib.py`, sha256 `0510f733097044caf473060d256e3cb1a4c3f4dbfe23504340825eafd745e8b2`.
