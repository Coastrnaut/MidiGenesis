# Repair, revision loops and diagnosis: what 14 research items still need

Code read at origin/main 39b9708eaf (2026-12-22). Everything here is by reading; no program, build or test was run.
One line per item is in `rp-loop-c.tsv`.

| Result | Items |
| --- | --- |
| met | RP-435 |
| covered by an open id | RP-510, RP-563, RP-620, RP-652 |
| duplicate | RP-455 and RP-561 (of RP-511), RP-562 (of RP-512), RP-614 (of RP-629 and RP-511) |
| needs a run | RP-629 |
| needs engineering | RP-512, RP-515 |
| owner | RP-511, RP-559 |

## Real gaps, most important first

1. **The step-by-step revision loop forgets what it fixed.** `src/orchestration/durable_critique.cpp:337-341` calls the
   loop one step at a time, so the list of resolved findings (`critique_iteration.cpp:397-404`) is empty at every step.
   A fault fixed in step 1 can return in step 2 if another one goes away. `compose` also leaves all opt-in checks off
   (`full_song_workflow.cpp:783-786`). No id covers the first part. Task T1.
2. **The reviser still aims at three measures our own audit found unsound:** leap recovery, gap fill and accent
   alignment (`src/evolution/critic_guided.cpp:290-292`, reused in `independent_critic.cpp:69`). Covered by MG-2016 AC-3,
   which is pending.
3. **Three of six brief checks are missing from the one-change test:** duration, genre and instruments. Task T2.

**Two open ids disagree.** MG-2015 AC-5 fails when a metric drop rejects a valid revision. MG-2016 AC-1 accepts a
revision only when no other fact leaves its band, although it calls the bands advisory. Engineering should settle which
rule holds before building either.

## Engineering tasks

**T1 (RP-512). Carry resolved findings across steps.**
- Change: in `src/orchestration/durable_critique.cpp` around line 337, pass the findings resolved by earlier kept steps
  into each step, store them with the recorded step, and rebuild them when the loop is reopened. Turn `keepObligations`
  on for the compose review stage (`src/orchestration/full_song_workflow.cpp:783-786`). Other defaults and old recorded
  loops stay as they are.
- Test: a two-step durable loop with a planted second candidate that lowers the total but brings back the finding fixed
  in step 1. It must be rejected with `breaks prior obligation`. Repeat after closing and reopening between the steps.
  Planted failure: with today's empty list the candidate is accepted, so the test must fail on the present code.
- Place: an amendment to MG-2379 (pending; its spec has the policy for one call only), or a new id.

**T2 (RP-515). One-change tests for the other brief checks.**
- Change: extend `briefCheckerMutations` (`src/orchestration/critique_counterfactual_checks.cpp:145`) with duration,
  genre and one required instrument. For each, add a harmless change that must still pass (for example a duration just
  inside the limit). Report wrong passes and wrong refusals per check.
- Test: each change flips only its own check, and each harmless change flips none. Planted failure: a checker whose
  duration result also reads the tempo must be caught. A tempo change also changes the length in seconds, so the
  duration case must keep that dependence apart (change the bar count, not the tempo).

## Run protocol

**P1 (RP-629). Repair one place, or start afresh?** Offline, no model, about 48 short commands. Exploratory: it is not a
registered entry and changes no claim. It can serve MG-2652 AC-1. Expected time is not known.
- Input: the 24 plans `tests/fixtures/r6/main/songs/main-01.mgl` to `main-24.mgl`, each with its brief
  `tests/fixtures/r6/main/sidecars/main-NN.targets.json`. No sealed data.
- Limit per song, fixed before any arm runs: compile once with
  `midigenesis mgl compile PLAN --out S1.mid --seed 1 --no-guard-pad-bass`. Take the first track with role LEAD (else
  MELODY, else the first pitched track that is not bass) and the first section of at least 8 bars where it plays; use
  that section's first 8 bars. Limit: `max_pitch` = highest note there minus 2 semitones. Write
  `{"track","from_bar","to_bar","kind":"max_pitch","bound"}` to C.json and commit all 24 files' SHA-256 first.
- Commands: `midigenesis_ws import PLAN --into DIR --json`, then for each arm in a fresh copy of DIR:
  `midigenesis_ws studio auto revise --project DIR --plan PLAN --constraint C.json --arm located-repair|resample
  --rounds 8 --seed-base 1000 --brief TARGETS --json`. Export the draft branch with
  `midigenesis_ws export DIR --branch auto/revise-1 --out A.mid`.
- Count per arm: songs fixed after 1 to 8 tries, tries refused and why, brief checks broken, notes changed outside the
  8 bars. Read three stop rules from the same record, with no extra runs: stop when fixed, stop after two tries without
  gain, always 8.
- Checks that must hold: a second run gives the same record hash; both arms spend 8 tries; no kept result breaks a brief
  check that held at the start; located repair changes no note outside the 8 bars; the kept result is never worse than
  the start. Any failure is a defect to report.
- Answer: exact McNemar test on fixed or not fixed after 8 tries. One arm is called better only if p < 0.05. With fewer
  than 6 songs where the arms differ, p cannot reach 0.05: report "not estimable". Drop and list a song whose
  `initial_distance` is 0 or whose plan does not compile. No limit is changed after seeing results.

## For the owner

- RP-511 and RP-559 (and RP-337, which asks the same): do you want a new paid or subscription run comparing located
  feedback with plain retries? Until then the papers can only say this is untested.

## Papers

No wrong statement found on this theme. `manuscript.md:776-778` and `:812-814` state one and two repair turns correctly
for the pinned build, and `:1141` gives E47 with its weak starting point (163 of 283 places named before any fault).
Two suggestions, both optional:
- The note "Two builds" (`manuscript.md:254-261`) lists later changes. A repair request that now carries full messages,
  hints and the rejected plan could be added when that list is next revised, if it was in the RC1 build. I did not check
  which build got it first.
- If the diagnose tool's 278 of 283 is ever quoted, give the random locator's 93.2% beside it.

Correction to an earlier table: `pending-triage.tsv` names MG-1254 for RP-620. MG-1254 is grammar-constrained decoding.

## Not checked

- Whether any test named here passes today; I read them only.
- Whether duration, genre and instrument checks are tested one by one elsewhere; I searched test names and the mutation
  test, not every file.
- The P1 commands were read from the source, not tried. Try song 1 first and fix the wording if an option is refused.
- Why the critic's own sentences were called contradicted in 377 of 709 cases (E48).

2026-12-24 18:16 EST, RP-614 (R190, exploratory, offline, no model, drop build-proto-c3c9a59fe9). Fixed-rule located repair (`studio auto revise --arm located-repair`) against budget-matched resampling (`--arm resample`), 8 rounds each, seed base 1000, on the 24 repository fixtures main-01..24 (start = import at seed 1, no pad-bass guard; constraint = max_pitch, bound 2 below the window's top note, first 8 bars of the first 8-bar section where the target track plays; plan.md sha256 7589e707334fb02de7538f773e82cbf9873ea3703d4130ff9fd3e1bbfa9bd724 and constraints.sha256 written before any arm ran). Primary set (the first engine-driven pitched track, deviation 1 in plan.md): each arm fixed 1 of 24 (main-13, initial distance 1); 0 discordant cases, exact McNemar p = 1.0, verdict "not estimable" (fewer than 6 discordant). In 23 of 24 cases the two arms gave the same distance curve round for round (main-15 differed on the way, same final 2), because the located rule regenerates the window with the same engine and seed a full resample uses; 15 of 24 target windows (comp, pad and stab engines) had the same notes at seeds 1, 1001 and 1002 (seedcheck.tsv), so neither arm could move them (0 accepted rounds). Where they differ is what else changes: located repair changed 0 bars outside its window, resample kept a candidate in 9 cases and changed 8-32 bars of the same track outside the window in 7 of them (in the other 2 the track plays only in the window's section). No round was refused, no brief re-check broke, no kept window lost half its notes (hidden check), no other track changed, the kept result was never worse than the start, and a repeat of every primary run gave the same record sha256. Stop rules from the same records: stop-when-fixed and always-8 fixed 1 of 24 in both arms; stop-after-two-flat-rounds stopped at round 2-5 and lost no fix in this set but missed later distance gains in main-08, -09, -15 and -20. P1-literal target (the LEAD, mostly a THEME track): located repair was refused before any round in 22 of 23 cases (`not_located:mgl.tx.no_engine`), one case dropped (no 8-bar section). Reading: with today's engines, fixed-rule located repair is not a different search from resampling inside the window; it is resampling with the rest of the song held still. A real test of located repair needs a repair rule that is not the seed engine (for example transposing or re-voicing the offending notes) and targets whose engines vary with the seed. Table: R190/results.tsv; summary.json; runs/ hold every record and kept song.
