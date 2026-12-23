# Five research items that were "partly met" (RP-413, RP-372, RP-338, RP-375, RP-332)

Group R109, 2026-12-23, times in EST. Offline, 0 USD, exploratory; nothing here says how music sounds.

| Item | What was missing | Verdict | In one sentence |
|---|---|---|---|
| RP-413 | Dates of two plans, split of the E48 count, planted cases | **part** | Split done, most dates shown; six of nine faulty planted plans were accepted; finished studies cannot get a power plan afterwards. |
| RP-372 | A miss rate and an operating point | **part** | Both exist for made-up pairs; the 137 X8 sequences are lost and cannot be screened. |
| RP-338 | Guided against random search; X7 redesigned | **finished** | Critic-guided search did worse than random search; with two opposed objectives the trade-off front is large. |
| RP-375 | Audit of reference sets; album baseline | **part** | Audits are on record and a one-author baseline exists; a same-artist baseline needs human albums. |
| RP-332 | Withheld proposals per role; fixed against adaptive share | **part** | Recorded songs give the rate per role and a bound for sharing calls; the comparison itself needs new model runs. |

Plans were committed before the runs: A-C in `d17352743` (10:05:58), D in `0b21a7b67` (10:15:01; its text says 10:20 by mistake). Program:
`check-751711186f/bin` (`midigenesis_ws.exe` sha256 `89cb6c73f6114d5b`). Scripts and tables: `C:/GIT/MidiGenesis-tmp/research-r/runs109/`. Intervals: 95% bootstrap over songs or presets.

## Evidence

**RP-413.** *Split* (`e48_split.py`): 377 = 243 where the stated number was compared with another finding's number, and 134 where the bar range differed. In 87 of the 134 the
number itself was equal. *Factory-200*: the plan file was created 12-19 21:21:32; the first sends were at 23:45:31 and 23:59:11. It was edited later and no hash was stored with the
runs, so the wording at the first send, with its margin of 0.147, is not shown. *CHART v2 check*: main names the hash of the plan before the runs (`35ea9765f`, 12-18 15:30:58; amendment 3 in
`4aecbe850`, 16:50:57, before attempt 2 at 17:08:05). Attempt 1 used amendment 2 (`ad26e01f`), which no commit names. The plan itself was not found where I may look.
*Planted plans* (`planted_plans.py`, `mg_evidence freeze write` on a scratch copy): right in 4 of 10 (one sound plan accepted; too little power, "equivalent" without a margin and two main tests refused).
Accepted although faulty: margin of zero, no rule for missing data, no smallest n, power script without a hash, stated power 0.99 where 0.81 is true, smallest n 40 with 24 planned.
*Older safeguard tests* with planted cases, run again, pass: `budget_limits_check deadline`, `matched_budget_arms_check`, `reference_guard_check ac01/ac02`, `factory_interleave_check`.

**RP-372.** `mg_core_tests.exe originality_error_rates_check measure`, equal to `src/analysis/originality_error_rates.cpp:13-15` on main, at the shipped threshold:

| Mode | Copies missed | Other pairs flagged |
|---|---|---|
| top line | 100 of 160 | 10 of 100 |
| all voices | 20 of 160 (all: two tracks) | 82 of 100 |
| combined | 20 of 160 (all: added notes) | 9 of 100 |

Not covered: real music, songs over 100 notes, copies moved from major to minor. Each kind of copy is found always or never (20 of 20 or 0 of 20). The X8 files were lost on
2026-12-07. A screen of the regenerated plans would be a new sample and needs the owner's yes for the collection.

**RP-338.** *Search* (`critic_run.py`, `critic_stats.py`; `studio lab critic-ablation`, 24 songs, same number of proposals per arm):

| Proposals, seeds | Gain, guided | Gain, random | Difference | Songs better / worse | Wilcoxon p |
|---|---|---|---|---|---|
| 80, 10 seeds | 0.062 | 0.173 | -0.112 [-0.147, -0.077] | 2 / 22 | 3.0e-6 |
| 320, 5 seeds | 0.127 | 0.286 | -0.159 [-0.191, -0.126] | 0 / 24 | 1.2e-7 |

Six repeated songs were equal. The score is built from the critic's own metrics (`comparative_benchmark.cpp:196-203`), which should favour the critic. A
possible cause (`ops.py`, not tested): the critic never picks the velocity and arrangement edits that the random arm used most. *X7* (`pareto_run.py`, `pareto_stats.py`): among
its five objectives no pair was clearly opposed, so by the plan the lowest pair of all was used: onsets on beats against syncopation. On 24 other presets with 64
candidates each: correlation -0.92; front 17.3 of 64 against 4.7 when shuffled (+12.5 [10.4, 14.9]); a plain sum misses 34% [30, 38] of the front, a random order 73%. These two are almost mirror images. A less
obvious pair, added after the plan (section contrast against density consistency), gives -0.52, front 12.3, 37% missed. *E11* is reported (`technical-report.md:1515`).

**RP-375.** *Audits on main*: `specs/3705-*/evidence/run.md` and `specs/3704-*/evidence/run.md` record repeats removed (24,743), wrong matches removed (2,276), 7,315 artist groups and the
top-3 artist share per genre; `specs/3708-*/evidence/run.md` does so for Groove MIDI (39 beats, 4 drummers, one with 19). I found no check of genre labels by hand. *Palette* (`palette.py`):
one song against the programs of three others by the same author passes in 7,536 of 42,504 cases, 17.7% [6.4, 31.9]. That is above the 1 in 20 fixed before, so a pass does not
tell an album from loose songs. The programs come from role defaults, so this is no human artist's baseline. That needs licensed albums (owner decision).

**RP-332.** `roles.py`, `roles2.py`, from `result.json` only: 670 songs with role calls, 586 with tool loops. Only two roles staged model changes: the music theorist in 23 of 586
loops (none in 96%), the transition specialist in 48 (none in 92%). In the 201 evidence songs both are 0. "None" is not "withheld": most loops were cut off or hit a limit, and a role may see nothing to change.
With a fixed 4 calls per role (201 songs), 306 loops stopped at the limit; 66% [57, 74] of these were in songs with unused calls. Giving each one more call would cover 47% [40, 54], but only 9% [6, 13] if a role can
use just what earlier roles left. The plan's line against waste (under 1 in 10) was not met. Unused calls cost nothing; what is lost is a chance.
Needed: model runs with an adaptive arm under one limit, a logged reason for "no change", and an owner cap.

**The opposite view** (seed 1224 drew RP-413 and RP-372). *RP-413 is finished:* the rules exist and the rest is history. Rejected: the text asks for checks
before sealing, and the tool accepts six faulty plans. *RP-372 is finished:* it now has a miss rate and an operating point. Rejected: no screen of the 137 sequences was made.

## Outcome lines

- **RP-413:** part. E48 split 243 + 134; open: first wording of the Factory-200 plan, date of CHART amendment 2; `freeze write` accepts 6 of 9 planted faults (for engineering).
- **RP-372:** part. Combined mode, made-up pairs: 20 of 160 missed, 9 of 100 wrongly flagged; the X8 files are lost.
- **RP-338:** met. Guided minus random -0.112 and -0.159; X7 redesigned, front 17.3 of 64; E11 reported.
- **RP-375:** part. Audits recorded; one-author palette baseline 17.7%; same-artist baseline waits for licensed albums.
- **RP-332:** part. No model change in 96% and 92% of the loops of the two roles that staged any; adaptive share not run.

## Proposed text for the papers

1. `mgchart-manuscript.md:780` and `:1260`. OLD: "genre-statistics.json fc030899…" NEW: "genre-statistics.json 1cb0d0c8… (after amendment 19; first run fc030899…)". The file on main has the new hash.
2. `mgchart-manuscript.md:411-412`. OLD: "The protocol was written before the first send." NEW: "By its file time, the protocol was created about 2 h 24 min before the first send. It was edited later, and no hash of the first version was kept."
3. `technical-report.md:1354`, after "record of 2026-12-06)." NEW: "In a later exploratory test (2026-12-23, 24 songs, 80 proposals per arm), critic-guided search raised the shared score less than random search did: -0.112 [-0.147, -0.077]."
4. `technical-report.md:1793`, after "9 of 100 pairs that were not copies". NEW: "; the top-line mode missed 100 and flagged 10, the all-voice mode missed 20 and flagged 82".
5. `manuscript.md:1476` (T2). After "(6 blocks)" of the limit hits, NEW: "The 8-turn arm offered 5 to 8 turns, because the session limit is shared; 5 of 66 loops were offered 8." (`t2caps.py`)

## Not checked

The session record that might show the first Factory-200 wording; the CHART plan text; request logs; whether a role held back on purpose; the cause of the critic's loss; other builds. File times can be altered.

## Second reading (research lead, 2026-12-23)

- **Planted plans, corrected: 5 of 8 faulty plans were accepted, not 6 of 9.** The plan called "margin of zero" also names a margin of 0.3, so accepting it is
  right, and main's own test expects that. With a real margin of 0 or 0.0 the tool refuses. A margin of -0.5, tried by me, is accepted. The other five hold; I repeated two of them
  (smallest n above the planned n, stated power 0.99). None of the five is promised by the tool's contract, so they are missing checks, not broken ones.
- **Critic against random, counted again from the raw files:** -0.111 (2 songs better, 22 worse) and -0.159 (0 and 24). The first is -0.1115, so the table's -0.112 is a
  rounding slip. Both arms made the same number of proposals, but the critic's arm had about 10% fewer songs scored (61.5 against 68.1 per run, 246.6 against 269.9), because more of its
  proposals were refused. The score is not musical quality.
- **T2:** 11 songs with 6 loops each ran in the 8-turn arm; the offered turns are 5 to 8, as the page says.
- **Statistics file:** main holds `1cb0d0c8…` since 7299a328fd (amendment 19). All five paper changes are made, with -0.111.
