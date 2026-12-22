# Runs: RP-522 (export values), RP-629 (located repair), RP-357 (cost of repair)

Protocols: Protocol 1 of `rp-loop-j.md`, P1 of `rp-loop-c.md`, R1 of `rp-loop-r.md`. Offline, 0 USD, no model or network
call. Exploratory: no registered entry and no claim changes. This part was written before the first result (2026-12-22,
13:50 EST).

**Programs.** `C:/GIT/MidiGenesis-tmp/chart2/lock-r2/repin-d68d11025a/bin/` (source d68d11025a). `midigenesis.exe` sha256
`0f8e3df438520f925c9fe6f2fc73085c753ea1778f3575a26f543f59935c8deb`, `midigenesis_ws.exe` sha256
`33bab5a161840a323804ceea76719aad73cb709b2dfa1a226562e965a08c5327`. One program at a time, 120 s limit each, batches of
about one minute, no batch while the QUIET file exists.

**Inputs.** Copies of the 24 plans `tests/fixtures/r6/main/songs/main-NN.mgl` and briefs `sidecars/main-NN.targets.json`.
Their hash list `inputs.sha256` has sha256 `edbd7e4cf9c4df256601e82356b0259f49d9e2842f60ad1a8294de1e482d644f`.
Planted plan `planted.mgl`: `6c684ddeca818f264a19c6c7ddf8153f0d2b630e84537ab946d1712c23a8546a`.

**Scripts** (work folder `C:/GIT/MidiGenesis-tmp/research-r/runs-3/`): `common.py` `eb0bfba3...`, `p1_export.py`
`17f3ec85...`, `p2_repair.py` `6a5e1036...`. They were tried only on hand-made numbers and two made-up plans.

## A. RP-522: how many exported notes have a wrong written value or an unlisted loss?

- Commands, per plan: `midigenesis mgl compile PLAN --seed 1 --out X.mid --project X.mgproj`, then
  `midigenesis export X.mgproj --dir OUT --no-audio`. 25 plans, 50 commands.
- Count: a note or rest is wrong when type x dots (x `<time-modification>`, if written) is not its `<duration>`.
- Unlisted: a kind of plan data in `X.mgproj` that is neither in the texts of `full_composition.mid` nor in
  `export_report.json`. Kinds: part role, section name, type, energy and tension (values other than the neutral 0.5),
  motif, chord, articulation. A track name that happens to equal a role does not count as the role.
- Planted plan: a 1.25-quarter note, an empty 7/8 bar and a beat of eighth triplets, with two roles, section types,
  energy and tension, one motif, chords and one accent.
- Controls: the reader accepts 5 right values and finds 4 wrong ones (done). One more export of the planted plan with
  `--song-marks` must make the list of unlisted kinds shorter if the marks hold plan data.
- Pass rule: the gap is confirmed if the planted plan has at least one mismatch and at least one unlisted kind; if it
  has none, tasks 1 and 2 of `rp-loop-j.md` are withdrawn. The 24 plans are counts per song without a threshold. The
  pooled share gets a 95% interval from resampling songs (10,000 draws, seed 20261222), as a description only.

## B. RP-629: repair one place, or start afresh?

- Limit per song: as in P1. "Plays" means at least one note starts in the section's first 8 bars. The 24 `C.json`
  files are written and their sha256 committed before any arm runs.
- Seeds 1001 to 1008, 8 tries, both arms, each arm run twice. Brief fields: tempo, metre, key, length, sections.
- Readouts and answer: as in P1 (exact McNemar on fixed after 8 tries, p < 0.05; fewer than 6 differing songs is
  "not estimable"). Exact 95% intervals for the share fixed per arm. A song whose arm is refused counts as not fixed.
- Checks: same record on the second run; both arms spend 8 tries; no kept result breaks a brief field that held; located
  repair moves no note outside the 8 bars; the kept result is never worse than the start.

**Changes to P1, made before any result:**
1. `studio auto revise` does not exist in this build (it came later, with 14a7310716, MG-2720); `studio auto` has other
   commands only. Smallest change: the script repeats the two arms of `src/orchestration/revision_arms.cpp` at
   d68d11025a with the build's own commands. Located repair is `mgl patch` with `regenerate_phrase` on the best song so
   far, after the same dry run at seed 1000. Resample is `mgl compile` at each seed. The brief is checked with
   `studio adherence`, whose fields come from the plan, so the script also checks that plan and brief ask for the same.
   The record is the script's, not the product's, and this makes many more commands than 48.
2. `--no-guard-pad-bass` is not an option of `mgl compile` here. The guard is off unless asked for, so it is left out.
3. There is no branch `auto/revise-1`. The kept song goes through a fresh workspace and is exported from `main`.

**Known before the run, from reading the plans:** the rule picks the first LEAD track, and in most plans that track
plays a written THEME without an ENGINE. `regenerate_phrase` refuses such a track, and a new seed should not change its
notes. "Not estimable" is therefore likely. The rule is not changed.

## C. RP-357: do accepted repairs cost novelty or section contrast?

- For each song: `midigenesis_ws studio analyze --all --input F.mgproj --json` on the song before (`main` of the imported
  plan) and after located repair (change 3 above). Read `development.novelty_ratio` and `arrangement.section_contrast`.
- Rule, as in R1: only songs with an accepted repair and both values known; "repairs lower it" only if an exact two-sided
  sign test gives p < 0.025, ties left out; fewer than 7 changed songs is "not estimable".
- Control: songs without an accepted repair are the same song analysed twice, and one file is analysed twice. Any
  difference, apart from version ids, voids the run.

### Limits for RP-629, fixed before any arm ran

Kind `max_pitch` for all. main-05 is left out: its first LEAD track (RIFF_GTR) plays in no section of at least 8 bars.
That leaves 23 songs. The song in the imported workspace equals the compiled one in all 23.

| Song | Track | Bars | Highest note allowed | sha256 of C.json |
| --- | --- | --- | --- | --- |
| main-01 | LEAD | 5-12 | 65 | `ccbb1f17211cac6ea1d158ce0785b06a41db47074f35d927c7c9175434e66201` |
| main-02 | LEAD | 5-12 | 69 | `f144d02f2214ee94eb2d4554ee6a41258659f71bfdbc5c7ff631998fadacf7f7` |
| main-03 | LEAD | 5-12 | 62 | `817dfd59455958ffea665bc907445f06aca8476f77cf874a0b749ca1f1081bee` |
| main-04 | RIFF_GTR | 13-20 | 57 | `868d58190c5b495ecfc545febacb23878764c7250d8b2c0899c37cac93d1e672` |
| main-06 | LEAD | 13-20 | 74 | `b107cd050d71bcc37abf8747e008487de493d644bd82e71edd5bc82a3eed1d3f` |
| main-07 | HORN | 5-12 | 72 | `afa1ebb7bb2efda4c3206c52e719a679f3bf07a2603ac46dc5dfffc708dbfc6c` |
| main-08 | LEAD | 5-12 | 75 | `762c6e824b76284ccca032638132c011086e7d63cdd2c93c150351fd11dcf6c4` |
| main-09 | LEAD | 5-12 | 72 | `1e6cb06d163a82b57ba4b37e9753a80a0ece1e6e78ab79454d904e37954c33eb` |
| main-10 | FIDDLE | 3-10 | 70 | `15987055b1d7ea2974451eb7abc16bb12ebf88a44b335c093e2c81bfe4212c6f` |
| main-11 | PIPE | 1-8 | 69 | `56f295b1d160f6fbf517a580cce4f31e201f8ae6aa80bb7147125db4bf75b384` |
| main-12 | VOICE | 1-8 | 67 | `e668bb17fc494e94c102c509c0ae68a6567780047c7b82aab1fbf1a3ac5821de` |
| main-13 | BELL | 9-16 | 68 | `e0fb7f21076b6045f76845dd88f0d77bf00126b6ac0df461495cd8f0df68bf66` |
| main-14 | HIGH | 9-16 | 74 | `c81b906aa33b67c8df35ff88409a56e36ef3180e0b74aba19d725d1bd03d71e1` |
| main-15 | MELODY | 17-24 | 68 | `a565f04e50d92867177230d2cb4dd27aa17e7f2b42e36b7dcf681642607d695c` |
| main-16 | LEAD | 17-24 | 71 | `8c8f59267505784c22a45347fc357159e0f8265c7dca377b18598675c80ebc26` |
| main-17 | LEAD | 33-40 | 72 | `f98d2569d30589b83fd4d294188851719662eaeeb2e57838639c77a12a41561c` |
| main-18 | LEAD | 33-40 | 79 | `500e11e57b78b51e1b4b8ce36c1dc6698482ab01e9a46fe96f1d851ff2f22aeb` |
| main-19 | LEAD | 9-16 | 67 | `98f5f56c42a2daf6a00d7ad55fcca301f7401b0d0f411fe1383e5785c7376142` |
| main-20 | LEAD | 21-28 | 82 | `48588f6ba95a2d683c058bdba3a53ef5b02ec25a9266df9425e3c92aab4065e1` |
| main-21 | LEAD | 9-16 | 75 | `55a9e349d1ce7c2369f58fcfe2f102b887c2be4f8dfcd08ef123d385e9de61f4` |
| main-22 | VIOLIN | 1-8 | 75 | `e60947f861ae8a4b27a40919e25a64881c1b354d8ff856e916d2cc709d3ef876` |
| main-23 | LEAD | 1-8 | 77 | `2843e5b79bc9c06e1acdb1fc81064fe5b4b87562efff1e7941e9025e15cfe338` |
| main-24 | VIOLIN | 1-8 | 69 | `87e3fe9e6e5030b511bd2ebcad06687b38a3d61850aa8f4549d794601236d20d` |

## Results

2026-12-22, 13:50 to 13:57 EST. 1,205 program starts (trials not counted); 44 ended with an error, all of them the refusal described under B.

### A. RP-522: the gap is confirmed, in a narrower form

- **Planted plan (decides the pass rule).** 4 wrong values: the 1.25-quarter note is a plain quarter, two empty 7/8 bars
  are half rests, and a rest of 2.75 quarters is a half rest. Seven kinds are lost without an item: part role, section
  type, energy, tension, motif, chord and articulation. Both parts of the rule are met, so tasks 1 and 2 stand.
- **Triplets.** They are written as 180, 120 and 180 ticks (dotted 16th, 16th, dotted 16th) with no
  `<time-modification>`. Their values fit their durations, so this count does not catch them. The report lists the two
  moved onsets as "microtiming".
- **The 24 plans.** No note has a wrong value (0 of 23,430). 236 of 9,358 rests do: 2.5%, 95% interval 0.6% to 5.0% when
  songs are resampled. All 236 are in 5 songs. They are rests of 5/8 quarter (180), 7/8 quarter (41) and 15/8 quarters
  (15). A second count without the XML parser gives the same numbers.
- **Unlisted loss.** In all 24 songs the MIDI file and the report say nothing about part roles, section types, section
  energy, motifs and chords. Section names are kept as markers, and many of them hint at the type. No song uses tension
  or articulations.
- **Control.** With `--song-marks` the planted list loses only the part roles. The chords are written too, as
  `mg:chord {...}`, but the script looked for the bare chord name and still counted them as missing. This fault does not
  touch the counts above: plain exports hold only track names, section names and, in two songs, a key text.

| Song | Notes (0 wrong) | Rests | Rests wrong | Roles lost | Types | Energy | Motifs | Chords |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| main-01 | 1158 | 387 | 0 | 4 | 6 | 3 | 2 | 40 |
| main-02 | 966 | 582 | 0 | 5 | 6 | 3 | 2 | 40 |
| main-03 | 1178 | 350 | 0 | 4 | 6 | 3 | 2 | 40 |
| main-04 | 1748 | 628 | 0 | 5 | 7 | 5 | 1 | 52 |
| main-05 | 1203 | 619 | 0 | 5 | 7 | 4 | 1 | 44 |
| main-06 | 1280 | 620 | 0 | 5 | 7 | 5 | 1 | 52 |
| main-07 | 1579 | 730 | 71 | 5 | 4 | 2 | 1 | 52 |
| main-08 | 964 | 438 | 20 | 5 | 4 | 2 | 1 | 52 |
| main-09 | 1405 | 626 | 71 | 5 | 4 | 2 | 1 | 52 |
| main-10 | 468 | 6 | 0 | 3 | 6 | 3 | 2 | 36 |
| main-11 | 1467 | 225 | 0 | 4 | 5 | 2 | 1 | 40 |
| main-12 | 692 | 0 | 0 | 3 | 5 | 2 | 2 | 40 |
| main-13 | 390 | 71 | 32 | 4 | 3 | 2 | 1 | 32 |
| main-14 | 338 | 20 | 0 | 3 | 3 | 2 | 1 | 32 |
| main-15 | 365 | 216 | 0 | 3 | 3 | 1 | 1 | 40 |
| main-16 | 1980 | 1384 | 0 | 4 | 6 | 5 | 1 | 64 |
| main-17 | 1111 | 651 | 0 | 4 | 4 | 4 | 1 | 48 |
| main-18 | 1164 | 575 | 0 | 4 | 4 | 4 | 1 | 48 |
| main-19 | 888 | 383 | 0 | 4 | 5 | 2 | 1 | 36 |
| main-20 | 1383 | 530 | 0 | 4 | 5 | 3 | 1 | 52 |
| main-21 | 601 | 277 | 42 | 4 | 5 | 2 | 1 | 36 |
| main-22 | 500 | 12 | 0 | 4 | 4 | 1 | 2 | 28 |
| main-23 | 294 | 0 | 0 | 3 | 4 | 1 | 1 | 28 |
| main-24 | 308 | 28 | 0 | 4 | 4 | 1 | 2 | 28 |

This shows what the score says, not how a notation program or a reader handles it. It covers build d68d11025a.

### B. RP-629: not estimable

- **Located repair was refused in 22 of 23 songs** (`mgl.tx.no_engine`): the chosen LEAD track plays a written THEME and
  has no ENGINE. In the same 22 songs, 8 new seeds never changed the number of notes above the limit.
- **Fixed after 8 tries: 0 of 23 in both arms** (exact 95% interval 0% to 14.8% each). No song differs between the arms;
  McNemar p = 1. With fewer than 6 differing songs the answer is "not estimable".
- **main-20, the only song where both arms ran.** Both went from 10 notes above the limit to 9, at the fifth try.
  Located repair changed no note outside the 8 bars. Resample replaced 645 of the 1,327 notes outside them (590 drums, 55 lead).
- **Stop rules (tries spent, all songs).** Located repair: 8 when fixed, 2 after two tries without gain, 8 always.
  Resample: 184, 46 and 184. Nothing was fixed under any rule. In main-20 the two-try rule stops before the gain.
- **Tries refused:** none by the brief check, and no brief field broke.
- **Checks.** Held: same record on the second run (46 of 46), no broken brief field kept, no note moved outside by located
  repair, never worse than the start, plan and brief ask for the same in 23 of 23. **Not held:** both arms spend 8 tries
  (located repair did so in 1 song of 23). The cause is the refusal, which is documented behaviour and not a new defect.

**Two faults in the protocol, found by running it.** (1) The limit falls on tracks that neither arm can change. (2) Both
arms use the same seeds, and `regenerate_phrase` compiles the whole plan at that seed and keeps only the 8 bars. So both
arms draw the same bars: in main-20 the 8 distances are equal and the kept 56 notes are identical. Only the brief check
or a refusal can make the arms differ, so "fixed or not" cannot show an advantage of repair even with ENGINE tracks. Any new run
should choose ENGINE tracks, give the arms different seeds, and count the notes changed outside the bars as an outcome.

This does not show that located repair helps, or that it does not.

### C. RP-357: not estimable

- Only main-20 had an accepted repair, far below the 7 changed songs needed. `development.novelty_ratio` went from 0.708 to 0.700
  and `arrangement.section_contrast` from 0.308 to 0.304. One song is no evidence either way.
- Controls held: the 22 unrepaired songs gave equal results in both analyses, and one file analysed twice was equal.

### Exclusions and changes after the start

main-05 is the only exclusion, in B and C. Nothing was tuned after a result, and no script changed after the first
commit. `check.py` (the second count, and the look into main-20) was written after the results. No change to a protocol
beyond the three under B.
