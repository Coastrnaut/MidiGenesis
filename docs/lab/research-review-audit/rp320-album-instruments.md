# RP-320: album checks, and what E31 can say about a shared bible

Desk study, 2026-12-22 (EST). Product code read at origin/main `e6a6f24ae1`. No product program was run, nothing was
built, no model was called. The recorded E31 run was read only (`MidiGenesis-out/rc1/offline/E31-r2/E-31`).

## Answer

**The question is still open. RP-320 is not met.**

| Part of the acceptance | State |
|---|---|
| Album constraints become checked instruments | **Mostly met.** Every declared constraint has a check on main. The harmonic signature has no command of its own |
| E31 reports cross-track motif links | **Not met.** E31 is `not_estimable`: its build had no link command. Main has one now |
| E31 reports diversity | **Not met.** The E31 analysis always writes `not_estimable`, also on main |
| The three-arm contrast of study 8 | **Not met.** No arm "bible minus motif and arc" was ever registered or run, and E31's arms B and C are the same music |

A rerun of E31 as it stands would not answer the question either. The reasons are below.

## 1. The checks

"c6-056/057" in the ledger stands for the research ids R6-056 and R6-057
(`docs/lab/round6/tools/r6_themes.py` at `f91f77541`, theme T13). They became MG-695 and MG-702. "State" is the state in
main's ledger.

| Declared in the album | Check on main | State |
|---|---|---|
| Palette | `studio album check`; graded reading in `studio album timbre` | MG-695, MG-2667 pass |
| Harmonic signature | `checkAlbumConstraints` (`src/composer/album_metrics.cpp:607`), called only by `studio auto album` (`src/composer/autonomous_album.cpp:228`) | MG-695 pass; **no command for an album made another way** |
| Order under a named profile | `studio album arc --order-profile` | MG-702 pass |
| Near-duplicate songs | `studio album duplicates` | MG-746 pass |
| Key, tempo and seam relations | `studio album relations` | MG-759 pass |
| Declared motifs, against chance | `studio album motif-map` | MG-703 pass |
| Undeclared shared figures, against chance | `studio album links` (`src/cli/studio/studio_album_links.cpp`) | MG-1234: on main, ledger still `pending` |

RP-220's 14 planted cases exist too (MG-3824 pass, `tests/fixtures/album_stage/planted/cases.json`). RP-220 deviation 001
asked for a 15th, FX-A4-F2. "Checked" means a check exists and has a planted test. It says nothing about how an album sounds.

## 2. What the recorded E31 run shows

E31 is `not_estimable` and keeps p = 1 (`docs/lab/engineering/rounds/round6/results/E-31/result.md`;
`docs/lab/paper/manuscript.md:1138`). Arms: A album loop, B shared bible, C "independent" songs. The counts below are new.
They come from the saved command replies, through `rp320_e31_arms.py` beside this file. They describe the run and are not
a result for the claim.

1. **B and C are the same music.** All 432 song pairs have the same score hash and the same MIDI file. Earlier records said
   this from the code (`agents-1210b/b33-e31-notes-rulings-draft.md`, note 3); the files now confirm it. The link command
   would give B minus C = 0 on this run, apart from any difference in what the two bibles hold out, and both declare no
   motif.
2. **The three seeds are one seed in B and C.** All 144 album tracks have one MIDI file over the 3 seeds in B, and in C.
   None of the 864 `album add-track` calls passed a seed. In A, 114 of 144 tracks differ between seeds.
3. **A differs from B in more than the album loop.** No A score equals its B score (0 of 432), though 90 of 432 MIDI files
   do (5 songs). A gets its own loop per song and its own seed. The album-level step changed little: 6 repairs
   accepted and 70 refused over 72 albums.
4. **The bible held nothing to share.** It declared no motif, palette or signature (`results/E-31/deviations.md`). All
   720 song-to-song relations in B and C were declared `free`. The only items in A's checks were duplicate pairs (1,080).
   So "relations pass 0.0" in `result.json` means **nothing was declared**, not that relations failed. MG-1136 (pass) has
   since replaced such zeros with null.
5. **Duplicate flags** were 260 of 1,080 pairs in A and 246 of 1,080 in B and in C, which are the recorded 3.61 and 3.42
   per album. This is a description: neighbouring albums share 5 of 6 songs, and no test was registered on it.

The registered primary leaves out the 9 albums with related songs, so it would use 15 albums. The entry's power figures
(0.98 at d 0.8) are for 24.

## 3. What still blocks a rerun

- The E31 step list still asks for the log with `--run <log_run>` (`scripts/experiments/e31/analysis.py:75`), which fails
  for album runs. `--album-run` exists (MG-1137 pass); the new entry version is MG-1138, `pending`.
- `studio album links` returns no contour rate, so the registered secondary A minus B on contour stays empty
  (`tools/evidence/entries/e31.cpp:230`).
- No command gives the registered diversity measure, and `e31.cpp` writes `not_estimable` for it.
- The function that passes a bible to each song (`realiseBibleArm`, MG-1235, `pending`) has no command. It applies the key
  and tempo band only. Its header says motif and palette application are not part of it, so it cannot by itself make a
  "shared motif" arm.
- **The link measure does not hold out changed motifs.** `album links` leaves out only exact statements of a declared
  motif; its own note says developed forms stay in. A bible that spreads a motif in varied forms would then raise the
  "undeclared" links by construction. Any new study must deal with this first.

## 4. Literature

The project's review (`docs/lab/literature-llm-composition.md`, section 3) covers album **order**: Neto et al. 2024 and
2025, and Herrmann et al. 2024. It notes that key distance between neighbouring tracks was mostly like random in Neto et
al. 2025. One web search on 2026-12-22 for motifs shared across separate songs returned only work on single songs. One
search does not show that no such work exists.

## 5. Draft protocol for study 8 (not registered, not approved, not run)

The original text of study 8 was not found among the files I may read. This draft follows the one-line finding in the
ledger. It is a new study and changes nothing in E31.

**Question.** With the same briefs and seeds, does a shared bible give more shared material across songs than independent
plans, and does its motif and arc part cause this, without less variety inside the album?

**Arms.** All offline, 0 USD, same build, no album loop and no repairs in any arm:
- **I**: six independent song plans.
- **S**: the same plans with the full bible applied (keys, tempo band, palette, signature, motif, arc).
- **S-**: as S, without motif and arc.

**Inputs.** 24 new album briefs with no song in two albums, written before any measurement. Each declares every bible field.
Three seeds, really passed to every song (`album add-track --song FILE.mgl --compile-seed N`).

**Checks before any result is read.** (1) The arms' MIDI hashes differ for every song that the bible changes, and seeds
differ. (2) `album motif-map` finds the motif in S. (3) Palette, signature and relations read "pass" in S; "not declared"
is never counted as a pass or a zero. If a check fails, the study stops as `not_estimable`.

**Measures.** Unit: album, mean of three seeds.
- Primary: `rate_over_chance` of `album links`, S minus I, with S's motif held out in **both** arms, varied forms included.
- Secondary: S minus S-; S- minus I; declared motif coverage over chance (a check of the treatment, not an effect).
- Variety, S against I: mean distance between songs on pitch-class and onset profiles, margin 0.05 as registered in E31.
- Reported beside them: duplicate pairs per album and the order percentile.

**Analysis.** Exact one-sided Wilcoxon signed-rank test on the 24 paired differences at 0.05, Hodges-Lehmann shift with a
95% bootstrap interval, Holm over the two link secondaries. Variety passes only if the lower bound is above -0.05.

**How to read it.** More links with variety kept: a shared bible adds undeclared shared material in these offline songs. More
links with variety lost: a trade-off. No difference: report the smallest effect 24 albums could show. No outcome says
that an album is better or sounds more coherent.

**Needed first.** A hold-out for varied motifs, a variety measure, a command for the signature check and a way to apply all
bible fields to a plan.

**Question for the owner.** Should this study be registered and engineering asked for these four parts, or should E31's
"not estimable" stand as the final word on C18-R2? The item is `park`, P3, and nothing depends on it today.

## Not checked

No command was run on a current build, so I did not test that `album links` works on the albums `auto album` saves. The
E31 songs themselves are not in the results bundle, so I computed no link or variety value. The papers in section 4 were
not reread.
