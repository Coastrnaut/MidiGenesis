# Brief to plan, plan inspection, CLI and studio parity, musician workflows (loop q)

2026-12-22 EST. Code read at origin/main f457162322. Everything below is by reading; nothing was built or run.
One line per item is in `rp-loop-q.tsv`. Brief and plan gaps already in `rp-loop-e.md` and `rp-loop-handoff.md` are not repeated.

## Real gaps

A person can see the plan and must approve it before any notes are made. Three faults mean that what they change there
may not be what is generated. No MG id was found for them. Ledger searches: "plan editor", "edited plan", "saved plan",
"plan preview", "edited field". The nearest are MG-2513 (role input after an upstream plan change) and MG-3775 (what a
reopened song shows), both pending; neither covers these.

| | What happens | Where |
|---|---|---|
| Q1 | A plan edit is dropped if the person presses Save before approving. | `src/gui/studio_shell.cpp:1201` |
| Q2 | Most Plan editor fields never reach the generation, and nothing says so. | `src/composer/ai_song_flow.cpp:144-183` |
| Q3 | A typed tempo or metre is replaced when brief and plan differ; the guide says the opposite. | `src/gui/ai_song_flow.cpp:396-409` |
| Q4 | Mood words match inside other words. | `src/ai/ai.cpp:764-765` |
| Q5 | The parity list says the CLI cannot export production MIDI; it can. | `tests/cli/studio/parity/parity-map.json` |

## Engineering tasks

**Q1. Keep a saved plan edit.** `setReviewSource` returns nothing as soon as the editor has a stored plan id, and
`PlanEditorPanel::save()` sets that id. `approvePlan` then uses the unedited AI plan (`src/gui/ai_song_flow.cpp:393`).
The editor itself tells people to press Save. Change: remember which proposal the editor was filled from, and use its
draft whether or not it was saved; ignore the editor only when another plan was opened. *Acceptance:* in the offscreen
test, change the first section to 12 bars, press Save, approve: the song has 12 bars there. Opening an unrelated stored
plan still leaves the proposal unchanged. *Planted failure:* today's line, which gives the AI plan's bar count. The
present test (`tests/gui/test_ai_song_flow.cpp:182-192`) covers only the unsaved case.

**Q2. Say which edits count.** `generationPlanText` uses name, key, tempo, metre, section names and bars. Edits to
instruments, genre, mood, target length, constraints and request text are stored with the approval but do nothing. A
key without a space ("F#m", "E") is ignored. A renamed section loses its type, energy and harmony, because the old
section is looked up by name. Change: apply each field, or name it before approval as "not used by the generation";
refuse a key that cannot be read; carry a renamed section's details over by position. *Acceptance:* (a) removing an
instrument either removes its track or shows the message; (b) "F#m" gives F# minor or a refusal; (c) renaming "verse"
to "verse 1" keeps its harmony. *Planted failure:* today's function, silent in all three.

**Q3. Respect a typed tempo or metre.** When brief and plan disagree, each such field is reset to the brief's or the
plan's value. With brief 120, plan 100 and 110 typed, the song gets 120 and the status says so only afterwards. The
MG-1280 spec settles the case where the person types the plan's own value, not a third value. Change: a third value
wins, or approval stops and asks. Also correct `docs/guides/ai-composer.md:1378-1380`, which says to type the plan's
value in the editor; the code uses a tick box. *Acceptance:* the case above gives 110 or a question, never a silent
120. *Planted failure:* today's loop.

**Q4. Whole words for mood.** Add to task T3 in `rp-loop-e.md`: "intense" is read as tense and "unhappy" as happy.
*Acceptance:* both give no mood; "tense" and "happy" still work. *Planted failure:* the present `find`.

**Q5. Correct two reasons in the parity list.** The export action and its folder dialog are both explained by a missing
CLI format, but `studio export --format production` exists and has a test
(`tests/cli/studio/export/studio_export_production.cmake`). *Acceptance:* the entries point to that command.
*Planted failure:* naming a command that does not exist fails the list's check.

## Run protocols (offline, no model calls)

**R1. How much the plan decides (RP-355).**
- *Input:* the 23 briefs with two Claude plans each, P002-P012 and P015-P026, in
  `.autonomy/evidence/MG-286/regen-20261208T183354Z-claude-direct-mgl/seed-2026/mgl` and `seed-7/mgl` (46 plans).
  Record the hash of each file. These are rerun plans, not the lost X8 plans; the result must say so.
- *Command:* `midigenesis mgl compile PLAN --seed N --out FILE.mid` for N = 1 to 10 (460 files), then
  `studio metrics batch --list LIST --all --out TABLE` with all files in LIST.
- *Measure:* drop metrics that are empty in any file or constant; scale each by its overall spread. Distance is the
  mean absolute difference. For each brief: *between* = the two plans at the same seed; *within* = two seeds of one
  plan. Report the ratio of the medians, with a 95% interval from 2,000 resamples of whole briefs (seed 20261222), and
  one row per preset.
- *Controls first:* the same plan and seed twice must give distance 0. Shuffling the plan labels within each brief must
  give an interval that contains 1. If either fails, stop.
- *Pass rule:* "the plan decides more than the seed" only if the whole interval is above 1; below 1 the reverse;
  otherwise "not shown". A plan that no longer compiles is listed and its brief left out; under 15 briefs, report no
  ratio. The metrics describe notes, not quality.

**R2. Musician scenarios (RP-760), one named build, one dated record.**
1. *One bar of my own fragment.* Input: a hand-written 8-bar song file with one off-scale note and one late note
   outside bar 5. Command: `studio part alternatives --track ID --start-bar 4 --end-bar 5 --n 5 --seed 1` with the base
   revision. Pass: at least two versions differ in bar 5, and every note outside bar 5, the two odd ones included, is
   identical in all five.
2. *A chord moved under a proposal.* Make a bass proposal, change the chord in that bar, then run
   `studio proposals check`. Pass: the proposal is not called current or fitting, and the bar is named. Control: rename
   another track instead; no warning.
3. *A/B keeps the place.* Run the `gui.ab_audition` tests offscreen on the same build. Pass: all pass.

## Papers

No wrong statement found, by keyword search only. One caution: reason C01-R3 (`docs/lab/paper/assertionoutline.md:32-33`)
says the plan can be inspected and corrected before any notes exist. That holds for unsaved edits to key, tempo, metre
and sections; Q1 to Q3 show where a correction is lost in the studio.

## Not checked

- Nothing was run, so Q1 to Q3 come from reading the code and its tests.
- The rerun plans were listed, not opened; whether all 46 compile on the present build is unknown.
- No full text was read for RP-394 and RP-646.
- Whether a fuzz test reaches the studio's own change-proposal path (RP-759).
- Main moved on to e1c8842c34 during the work; the later commits were not read.
