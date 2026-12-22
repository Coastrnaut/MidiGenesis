# Research loop i: discovery lab, blind comparisons, engines and symbolic checks

Written 2026-12-22 EST. Code read at main 39b9708eaf, research files at 6b94e0db22. One row per item is in
[rp-loop-i.tsv](rp-loop-i.tsv): 5 met, 1 covered, 3 need a run, 7 need engineering (three tasks, E1 to E3).
"By reading" means that no program or test was run. Two checks (RP-379, RP-772) were measured with my own MIDI reader.

## Real gaps

1. **The AI is told not to use two plan statements that work.** The default plan prompt says `FOLLOW` and `VARIATION`
   "are recorded but not realised" (`src/orchestration/prompt_kit.cpp:55-58`; the plan-from-spec prompt at `:220` says
   "Do not use"). The compiler realises both (`src/mgl/compiler.cpp:813` and `:987`; `docs/mgl/grammar.md:314-317`).
   `FOLLOW HARMONY` is the statement that fits a written melody to its chords. MG-3829 corrected only `VOICING`.
2. **The blind draw drops songs silently** (`src/analysis/listening/listening_draw.cpp:239`, caps at `:213-217` and
   `:252-259`). A reader of the key header cannot tell why a song was not drawn.
3. **A failed lab cycle does not name the target that blocked it** (`src/generators/discovery_lab.cpp:768`). In cycle
   c03, 6 of 38 candidates met the syncopation target, 2 met onset entropy and none met both. The report says only
   "not successful".

## Engineering tasks

**E1. Listening report and draw (RP-377, RP-378, RP-753; extend pending MG-1140).** In `listening_draw.cpp`, record every
pool row with its lane and one state: drawn, unselected, ineligible or omitted, with a reason, and mark a brief that has
only one usable take. In `studio_listen_sheet.cpp:173-357`, add discrimination (from repeated or catch pairs), skipped
candidates, replay count and play order. At `:298`, list weak excerpts as well as garbage ones, with brief and seed.
Acceptance: on the draw fixtures, the states of each lane sum to its pool rows. Planted failures: a row already used in
part A that leaves no record; a sheet with one weak rating that gives an empty defect list. MG-1140 must also settle
whether levels are matched by RMS (as built) or by BS.1770-5 loudness (as RP-482 asks).

**E2. Lab cycle report (RP-407, RP-770, RP-771; no id found for these parts).** In `discovery_lab.cpp` near `:768`, print
the number of candidates inside each target, the blocking target or pair of targets, the nearest miss, the seeds inside
per strategy, a hypothesis verdict, the reviewer label from `review.json`, a warning for lines with almost no leaps, and
a flag for rhythm-only strategies in a melody question. Acceptance: regenerate c03; the report names syncopation and
onset entropy as jointly blocking. Planted failure: a brief with an unreachable target whose report names no blocking
target must fail. MG-2401 (pending) already covers one row per identical output.

**E3. Role-level targets (RP-427; no id found).** The lab warns that its bands come from whole pieces, but it has none for
one role. Add bands per role from a named fixture set, with their source in the brief. Acceptance: a lead brief that uses
a whole-piece band is refused or marked. Planted failure: a bass brief with a lead band. Low priority: the lab runs only
from a test tool.

**E4. Plan prompt (found beside RP-436).** Add new prompt versions that no longer call `FOLLOW HARMONY` and `VARIATION`
without effect, as MG-3829 did for `VOICING`; keep the old versions and their hashes. Acceptance: a check like
`prompt_voicing_text_check` passes on the new texts. Planted failure: the version 2 text. The default version changes
only after a measured comparison.

## Run protocols (offline, no spend)

**R1 (RP-218), after MG-3835 starts.** Input: fixtures F01 to F12 from `mg_oracle_rp218_fixtures OUT_DIR`. Run
`cmake/owner/reaper_sandbox.cmake` once over all twelve, then `mg_repo_check daw-sandbox-receipt`. No seed is used. Pass
rule: C1 to C5 and C8 match (notes exact, tempo within 1 ms at each bar line) and each planted control M1 to M5 gives a
mismatch. C6 and C7 stay "not run" until MG-1157 and MG-1158 exist.

**R2 (RP-221).** First commit the checker for each of S01 to S12 as a dated deviation note. Write the 24 fixtures with
`studio smf write` (a plan where a score is needed), one passing and one failing file per check, and run each bound
checker once. Pass rule: the failing file gives the named code and the passing file does not. A check without a checker
is "not run (no executor)", never a pass. I did not confirm which command prints each code.

**R3 (RP-729).** Use one copied build, named by its sha256, after RP-214 has fixed its own.
- *Part A.* For every engine in `midigenesis strategies` that plays pitches: a one-track plan, 16 bars, C | G | Am | F, the
  engine's first role, seeds 1 to 8, `midigenesis mgl compile PLAN --seed S --out FILE`. For the 28 seed pairs, run
  `studio smf diff --what notes`; note change = 1 - exact / larger note count. Report the median per engine.
- *Part B.* The four plans in `tests/fixtures/album`, four variants of each kind: seeds 1 to 4; four lead engines fixed
  before the run; four edits of the main theme fixed before the run (as written, inverted, shifted by an eighth, last bar
  rewritten). Report note change and the spread of the RP-214 metric list for each kind.
- *Pass rule.* Seeds count as a useful choice only if their median spread is at least half that of the hook and of the
  engine variants, on at least half of the metrics, in at least 3 of 4 plans. Controls: a file against itself gives 0; an
  engine declared seed-independent gives 0; one planted changed note gives more than 0. This says nothing about quality.

## Measured results

**RP-379.** "E" gives the melody to an engine; "H" uses a written theme. All other tracks are identical in notes, length,
velocity, channel and other events.

| Song | Only in E (notes) | Only in H (notes) |
|---|---|---|
| folk_hill_road | FIDDLE 148 | FIDDLE_A 76, FIDDLE_B 76 |
| lofi_window_seat | LEAD 224 | LEAD_A 168, LEAD_B 88 |
| pop_paper_planes | LEAD 290 | VOX_VERSE 168, VOX_PRE 42, VOX_HOOK 264, BRIDGE_LEAD 40 |
| synthwave_night_drive | LEAD 184 | LEAD_V 112, LEAD_C 104 |
| boombap_corner_light | LEAD 355 | SAMPLE_TOP 200, HOOK_VIBES 76 |
| cinematic_first_light | LEAD 92 | HORNS 78, VIOLINS 29, VIOLINS_HI 52 |
| deephouse_after_hours | VOX 140 | VOX_HOOK 168, VOX_ADLIB 20 |
| neosoul_slow_hours | VOX 144 | VOX_VERSE 72, VOX_CHORUS 64 |

**RP-772.** In the four EP pilot songs the lead tracks cover every declared lead section, share no channel with another
track and play nowhere else. Bar 8 of the outro in 02_long_watch is silent because the plan writes a rest there.

## Not checked

- No product program, build, test or model was run, so "met" by reading rests on the test text and not on a fresh pass.
- No answer key was opened, and no sealed data was read. I found no recorded listening session.
- The engine sweep was not repeated on today's engines, and its raw output was not looked for.
- The manuscript says that levels are matched by RMS and that loudness is only logged (lines 1516 and 1931). That agrees
  with the code. I searched the paper only for loudness, lab, cookbook and seed wording.
