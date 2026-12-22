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

## Results

Not run yet.
