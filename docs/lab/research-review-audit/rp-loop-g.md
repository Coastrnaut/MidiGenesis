# Harmony, key, rhythm, groove and energy: 15 research items

Read on 2026-12-22 against origin/main 39b9708eaf. Everything here is by reading: no program, test or model was run.
Results per item are in `rp-loop-g.tsv`: 4 needs-run, 3 needs-engineering, 5 covered, 2 met, 1 duplicate.

## Real gaps (no engineering id found)

1. **Swing breaks ornaments** (RP-605). `applyGroove` moves only notes that sit exactly on the grid, but the ornament
   code leaves the grace note on the grid and pushes its main note off it.
2. **The table that admits human bands is out of date** (RP-533). It says "no registry metric" for measures that now exist.
3. **The motif report does not say what it never looks for** (RP-639).
4. **The key test set cannot supply enough seeds** (RP-403, RP-452), so a valid accuracy study cannot start yet.

## Engineering tasks

**E1. Keep a grace note with its main note under swing.** `src/generators/rhythm_arrangement.cpp:63` skips a note whose
start is off the grid step; `src/generators/melody.cpp:454-463` puts the ornament on the step and the main note up to an
eighth of a beat later. Worked example at 480 ticks per beat with `swing_8th` at amount 1.0: the ornament at tick 240
moves by 80 to 320; its main note at 300 stays. The ornament then sounds after the note it decorates. The strategy
`ornamented_phrase` and the restyle route both use this ornament code, and `song.cpp:1235` swings every track of a preset
that has a groove. Change: treat the pair as one unit and move both by the main note's shift, behind a version switch so
that stored songs replay the same. Acceptance: in that example the order and the 60-tick gap are kept; an off-grid note
with no partner still stays where it is; old versions give the same bytes. Planted failure: today's rule gives starts 320
and 300 and must be rejected.

**E2. Bring the band table up to date.** Six rows of `src/analysis/metric_style.cpp` (209, 211, 213, 215, 217, 223) say no
registry metric computes the measure. `src/analysis/metric_literature.cpp:361-390` now registers a metric citing the same
paper for each: melodic anchoring, structureness, beat synchronisation, swing ratio and exact section repeats. The table
is marked frozen and a reference file must equal it (`core.r6_style_bands`), so this needs a new table version, not an
edit. Change: name the metric in each row and judge whether its definition matches the paper's. No band is loaded by this
task (that is MG-2625). Acceptance: a check fails when a row says "no registry metric" while a registered metric cites the
same source. Planted failure: put today's swing-ratio row back.

**E3. State the search limits in the motif report.** `src/analysis/theme_search.cpp` searches the theme and its inversion
only. Add a field that lists what was not searched (retrograde at least; check augmentation, which MG-1885 will test).
Acceptance: a song whose only return is a retrograde gives no hit and the report names retrograde as not searched.
Planted failure: the same song with the field missing.

## Run protocols (offline, no cost)

**Protocol 1, key accuracy (RP-403 and RP-452).** Needs first: an option in the fixture generator
(`src/theory/fixtures_v1.cpp`, not the key estimator) for a new set with 20 new seeds. Input: 480 clear-key passages of 8
bars (24 keys x 20 seeds). Commands: `studio theory fixtures generate` with the new option, then
`studio theory key --batch --inputs LIST --estimator kk`, and again with `temperley`. Seeds are the clusters: 20, above
the validated minimum of 12. Pass rule, fixed before the run: at least 444 of 480 correct (one-sided exact binomial
against 0.90, p = 0.036). Report the cluster interval, and agreement with a key finder written separately. This is a new
later entry; E52 stays not_run.
The estimator files are under a frozen contract with a pending deviation entry: no change to them is proposed.

**Protocol 2, groove ranking (RP-640).** Input: six 8-bar kick and bass songs written by hand: alternating (interlock),
unison, unison shifted by an eighth, unison with 60-tick late bass, bass taken from another song, and drums only.
Command: `studio analyze --all --json --input FILE --seed 1` for each; the shuffled pairing is in the report (200 draws,
its own fixed seed). Pass rule per measure: `groove.kick_bass_alignment` ranks unison highest and above its shuffled mean;
`groove.complementary_coverage` ranks interlock highest; drums only is unknown. Expect alignment 0 for the alternating
song, below its shuffled mean. That follows from the formula, so it is a limit to print beside the measure, not a defect.

**Protocol 3, intended style against defect (RP-401).** Input: seven pairs written by hand, one intended and one broken
version each: open section end, plagal ending, dense but unsyncopated bar, high tension with low energy, late pickup,
accompaniment that follows (or ignores) a delayed cadence, constant lateness against jitter. Command as in Protocol 2.
Pass rule: the broken version gets a finding at the planted bar and the intended one gets none. Run it after MG-2282,
MG-2043, MG-3380 and MG-2079; before that, most pairs would fail for known reasons.

## Overlaps and records

- RP-579 repeats RP-533 and RP-538. RP-575 is a subset of RP-605 plus MG-2746. RP-452 and RP-403 need one run.
- Built on main with tests while the ledger still says pending: MG-3496 (30 ms downbeat delay), MG-1233 (shuffled groove
  baseline), MG-1263 (density levels), MG-2072 (drum feel). I did not check that every clause is met.
- **Wrong arithmetic in our own records.** 75 beats per minute per eighth is 37.5 per quarter, not 150. The equality is
  stated in the acceptance of RP-608, `evidence/literature/C01.json:1724`, `review-round7-C01.json:17` and `:136`, and
  `findings/RP-252.tsv:1120`. `C01.json:974` already says the two are not the same tempo. `assertionoutline.md:59` and
  `counterarguments.md:4,26` repeat the cited paper's example without the equality, but call it only a formatting gap.
  The figure was not found in the Markdown or TeX manuscripts.

## Not checked

- No test result was seen: "met" means that the code and a named test exist and that the ledger records a pass.
- The Text2Score paper was not reopened; the arithmetic is wrong whatever it prints.
- Whether a lead-entry time is reported (RP-537), and whether any paper says that dynamics are controllable beyond one
  phrase search (RP-575).
- Whether the motif detector finds an augmented return, and how phrase detection treats a long note in mid-phrase.
- "No id found" rests on word searches of names and acceptance texts in the engineering ledger; another wording may exist.
