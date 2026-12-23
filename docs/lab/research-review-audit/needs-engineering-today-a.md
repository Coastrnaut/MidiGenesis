# Is "needs engineering" still true? Twelve research items, part A (group R105)

2026-12-23 (EST). Items: RP-295, 377, 378, 427, 448, 459, 514, 515, 533, 535, 536, 553.

## Plan, written before the results

1. Main is read at `c5a5429958` with `git show`; nothing is built or run.
2. The engineering ledger is the copy of 2026-12-23 09:11 EST; reserved ids are in `alloc-after-q.md`.
3. For each item: what is missing for the person, whether the code on main still lacks it, and which engineering id has an
   acceptance text that covers it. The research item's own acceptance text decides, not its title.
4. Verdicts: finished, waits for an id, part finished, needs a new id, or not worth building.
5. Check of the method: three verdicts drawn with seed 1224 are argued the other way.

## Result

| Verdict | Number | Items |
|---|---|---|
| finished | 0 | |
| waits for ids that exist | 9 | RP-295, 378, 448, 459, 514, 515, 533, 535, 553 |
| part finished | 2 | RP-427, 536 |
| needs a new id | 1 | RP-377 |
| not worth building | 0 whole items | three small parts, for the lead: see RP-515 and RP-536 |

- **Most outcomes in the research ledger are out of date in one way.** On 2026-12-22 engineering made ids from research's
  own handoff (MG-3953 to MG-3980). Eleven of them cover gaps of these twelve items. All eleven are pending, so the gaps
  are still there on main.
- **Four outcomes say more is missing than is true today**: RP-377 (one of the two listening routes does report
  consistency), RP-427 (the open part is research's work), RP-536 (some transitions do read the chords on both sides) and
  RP-553 (the fence in `song create` has an id now).
- **MG-3979 has a hole in its test.** Its planted fault is a pool row that part A already used. None of the six recorded
  draw fixtures that end in a draw has such a row, so on those fixtures the fault would pass unseen.

How the findings were made: **ran** = a script of mine over files; **read** = program text or ledger text at `c5a5429958`;
**inferred** = concluded, not shown. No product program, test or build was run. "No id found" means: not found with the
words given, in 4,281 ledger entries and the reserved ids up to MG-4388.

## Item by item

### RP-295: fewer than 40 documents - waits for MG-1126

- Missing for the person: nobody is told when the number of documents passes its limit.
- Still true. Ran: **534** counted documents on main against the limit of 480
  (`tools/repo_check/data/docs-count-max.txt`). At `885dd5a460` the same script gives 480, the recorded number, with the
  same files. Since then 68 are new and 14 are gone. About 48 of the new ones are test data that need a rule, 16 are
  resource files, and about 3 are real pages.
- Read: `tests/repo_check/batches/r8-g12.cmake` only builds the arguments; the live test `governance.r8_docs_count_live`
  is not registered (removed by `cf1b87619f`, 2026-12-15). The paper README lists its 11 files: that part is met.
- MG-1126 (pending) names both the missing live test and the final total of 39 or fewer. To get under 40, the owner's
  answers asked for in `specs/3459-.../amendments/009.md` are also needed (taken from the earlier page, not checked again).
- The earlier page said 523 at `4ed0625108`; my script gives 529 there. Inferred: that page left out closed file names. My
  count uses path names only; no closed file was opened.

### RP-377: blind comparison report - needs a new id (task 1 below)

- Missing for the person: after `studio listen unblind` they cannot see how steady their choices were, how often they
  replayed a song, or which version they heard first.
- Still true for that route. Read: the sheet has the columns `part,item,file_a,file_b,choice,rating,time_est,reason`
  (`src/cli/studio/studio_listen_sheet.cpp:109`); the instructions allow replays (`studio_listen.cpp:92`) but give no
  place to note them. Preference, ties and not rated are separate already (`studio_listen_sheet.cpp:173-357`).
- The other route, `midigenesis listen package` and `rank`, does report repeated pairs and their consistency
  (`preference_loop.h:107-119`). The old outcome missed that.
- Ids: MG-3980 (pending) counts skipped and not rated items apart, and says that replays and play order are "left to
  MG-1140". **MG-1140's acceptance text names neither.** MG-2314 AC-1 (repeated pairs, consistency) extends MG-093, and
  MG-3740 AC-4 only plants catch pairs. Words tried: replay, replayed, times played, times heard, exposure, order heard,
  order played, heard first, play order, presentation order.

### RP-378: what the blind draw left out - waits for MG-3979

- Missing for the person: they are not told which songs the draw passed over, or why.
- Still true. Read: `src/analysis/listening/listening_draw.cpp:239` skips a row used in part A without a record; lines
  252-272 leave out lanes and unselected rows; the key holds totals only (`studio_listen.cpp:510-532`).
- Ran, on the b130 fixtures (the same files as main's `tests/analysis/listening/fixtures/draw_codes`): set A has 87 pool
  rows, of which 10 are named as drawn; 71 unselected and 6 that are not `.mid` appear only as totals. Of its 40 pairs, 18
  are drawn, 4 belong to named dropped briefs, and 18 (14 complete, 4 incomplete) leave no record.
- MG-3979 (pending) covers states per lane, reasons and the brief with one usable take. Two notes for engineering:
  - its planted fault needs a pool row used in part A. The recorded sets A, B, C, D, G3 and G5 have **none**; the row made
    in `test_listening_draw.cpp:174` has one and can be used;
  - its title and AC-1 speak of pool rows only. The 18 pairs without a record need the same states.
- The notes of MG-3979 and MG-3980 have the two research numbers swapped (3979 says RP-377, 3980 says RP-378).

### RP-427: discovery lab - part finished; the rest is mostly research's own

- Missing for the person: the lab judges a single part, such as a bass line, against targets made from whole pieces.
- Done (read): warnings for targets that do not separate and for factors that were not varied
  (`discovery_lab.cpp:456-476`), equal notes listed once (`:422-431`, MG-2138), near-duplicate filter (MG-1232), and a
  warning that the target is for whole pieces (`:244-245`, `:782`, MG-1272).
- Open with ids, all pending: MG-2401 (same result from other settings), MG-1803 AC-1 (written criteria), MG-1936 AC-1
  and MG-2061 AC-2 (targets per part).
- A brief can already give its own low and high target (`:163-168`). What is missing is the values. They wait for the
  owner's answers D1 to D10 in `docs/lab/paper/proposals/pg49-role-corpora.md`. The song statistics approved on
  2026-12-18 are for the genre CHART; whether they may serve here is for the lead to ask.

### RP-448: commit a refined song over MCP - waits for MG-3953

- Missing for the person: an assistant can improve a song and keep it, but cannot store it as a version of the project.
- Still true. Read: `song.propose` takes score text only (`song_workspace_tools.cpp:120-150`), `workspace.revise_song`
  takes only a list of edits (`workspace_tools.cpp:386-397`). MG-3953 (pending) covers the acceptance in AC-1 to AC-4.

### RP-459: ranking conflict and guards - waits for MG-3975 and MG-3956

- Missing for the person: over MCP they are not told that two goals pull against each other, and a campaign can lose the
  melody without a warning.
- Still true. Read: the reply of `evolve.rank` has no conflict part (`evolution_tools.cpp:714-729`);
  `campaign_guards.cpp:81-92` gives no finding for a lost melody. `studio lab rank` does have the conflict report, the
  weight sweep and Chebyshev (`ranking.h:156-197`). Both ids are pending.

### RP-514: is the finished song what was asked for - waits for MG-3958 and MG-3959

- Missing for the person: a song with three verses where verse, chorus, verse was asked for is reported as done.
- Still true. Read: `checkRequestedForm` (`adherence_instrument.cpp:596`) and `checkBriefForm` (`brief_form.cpp:110`) have
  no caller in `src`, `include` or `tools`.
- The other parts: claims without a measurement MG-2173 AC-3 and AC-4; refused text kept if the person agrees MG-1980
  AC-3 and MG-2595; class and place of a failure MG-2109 AC-2 (all pending); failure codes MG-763 (pass). Continuing from
  the stored step works in `studio song create --resume` (`studio_song.cpp:406`, `:913`); a restart from a chosen step is
  MG-2699 AC-1 (pending).

### RP-515: checks that fire only on their own fault - waits for MG-3978

- Missing for the person: nobody has shown that the checks for length, genre and instruments catch their own fault.
- Still true. Read: `critique_counterfactual_checks.cpp:145-195` changes tempo, key and metre only. MG-3978 (pending) adds
  the other three with counts of wrong passes and wrong refusals. Checks by rule exist already.
- Part without an id: a musician's own requirement, applied to later songs. The workspace can store such requirements
  (`src/workspace/commands.cpp:95-103`, 14 kinds in `state.h:37`), but `checkIntent` (`lead_composer.cpp:813`) reads the
  plan, not the notes, and only tests call it. Words tried: musician or user with constraint, requirement, rule or check;
  added, own or custom criteria. **My advice: not now.** Build MG-3958 first, then decide whether stored requirements join
  that check.

### RP-533: chord measures compared with human music - waits for MG-3977 and others

- Missing for the person: a chord-tone score has no human value beside it, and the program's own table says that some
  measures do not exist although they do.
- Still true. Read: `metric_style.cpp:208-217` and `:222-223` against `metric_literature.cpp:356-392`; `kFrozenBands` is
  empty (`:227`).
- Ran: the human song statistics now on main (`resources/analysis/statistics/genre-statistics.json`, 22,202 songs) have
  **no value at all** for the four chord measures I looked up: 22,202 of 22,202 unknown each. Inferred: these files carry
  no chord map. So they cannot give a chord-tone band as they are.
- Ids, all pending: MG-3977 (second version of the table), MG-2625 AC-6 to AC-10, MG-2049 AC-1 (kinds of non-chord
  tones), MG-1889 AC-3 (chords taken from the notes), MG-2043 AC-2 (scope).
- Note for MG-3977: the rows at `:192-197` say that no measure counts melody notes on a chord tone at their onset.
  `harmony.melody_onset_chord_tone_ratio` (`metric_literature.cpp:356`) does. The scope of MG-3977 lists only the rows with
  "no registry metric", so this row should be named too.

### RP-535: a return or only a loop - waits for MG-3963

- Missing for the person: the hook report calls the second pass of a loop a return.
- Still true. Read: `hook_recurrence.cpp:510-530` counts every later place. MG-3963 (pending) adds repeat, after rest and
  return. Upper limits are MG-1466, MG-2047, MG-2636 and MG-2637; the long-range measure is MG-2030 AC-3 (all pending).
- New since the review: MG-2030 shows "no human reference" until research names one. The statistics file has
  `form.structureness_long` for 22,186 human songs (middle value 0.675, ran). Whether it may be named as that reference is
  a small research task, not an engineering one. The file says of itself that it is not a quality measure.

### RP-536: phrase ends and transitions - part finished; the rest waits for MG-1987

- Missing for the person: a drum fill leads out of one section without looking at the next.
- Partly out of date. Read: two transition kinds read the chord on the other side (`transition_generation.cpp:60-78`,
  `:144-156`, `:165-192`). Six seam measures exist (`metric_seam.cpp:21-26`). `generate --drums-follow-parts` (MG-2073,
  pass) fits the closing fill to the other parts of its own bar.
- Still true for fills: `tr_drum_fill` (`:101-117`) and `section_fill.cpp:14` read no notes.
- MG-1987 AC-1 (pending) asks for transitions made from both sections and checked on both sides. Its artifact is "album",
  though its source (R-IDEA-22743) speaks of fills and pickups between sections. Note: name section fills in its scope.
- Two parts without an id: a check of the theme type (sentence or period) and a test against a copy baseline. Words tried:
  theme type, sentence form, period form, antecedent, consequent, copy baseline. **My advice: not now.** Theme types are
  generated (MG-224) and can be chosen by name (`builder_aliases.cpp:24-36`), so the person knows what they asked for. The
  one registered test nearby (E17, phrase ends) gave the same value on all 24 songs: no evidence of a benefit, and none
  against it.

### RP-553: format failures and model failures - waits for MG-3966 and MG-4205

- Missing for the person: a model that wraps a correct plan in a code fence is marked as having failed.
- Still true. Read: `comparative_benchmark.cpp:527-543` returns an empty plan for a fenced JSON plan;
  `studio_provider.cpp:470-471` refuses it in `song create`. The run that showed this is in `read-only-faults-2.md`; I did
  not repeat it.
- MG-3966 (pending) reads it and counts wrapping per model. MG-4205 AC-4 (pending) covers `song create`, for one fence
  only; text around the plan is not named there. The other failure classes: MG-2109, MG-2717, MG-1769, MG-2595, MG-1980,
  MG-1361, MG-1362, MG-2322 (all pending).

## Ready task

**1. The listening sheet records replays and what was heard first, and the result shows how steady the choices were**
(RP-377; a new id, or an addition to MG-1140 while it is pending)

- Evidence: `studio_listen_sheet.cpp:109` (no such columns), `studio_listen.cpp:92` (replays allowed), MG-3980 leaves both
  to MG-1140, whose acceptance names neither.
- Change: a new sheet version adds the optional columns `replays` and `heard_first`; the packet can hold repeated pairs, as
  `listen package` already does; the result shows consistency, replays and order in fields of their own, apart from
  preference, and only after the ratings are locked.
- Test: a made-up sheet with two repeated pairs, one answered the same and one not, gives consistency 1 of 2 and an
  unchanged preference count; without repeated pairs it says "not measured"; sheets of version 2 read as "not recorded"
  and all their present fields stay byte-identical.
- Planted faults: the repeated answer counted as a second preference; an empty replay cell read as 0; the order on the
  sheet reported as the order heard.

Notes for ids that exist (no new id): MG-3979 (fixture row, pairs, swapped research numbers), MG-3977 (the onset row),
MG-1987 (name section fills), MG-4205 (text around the plan).

## Check of the method

Seed 1224 (`random.Random(1224).sample` over the items in order) drew RP-377, RP-378 and RP-514.

- **RP-377, argued: no new id is needed.** MG-3980 hands replays and order to MG-1140, and MG-2314 has consistency. Read
  again: MG-1140's text has neither word, and MG-2314 belongs to the older route. The verdict stays, but an addition to
  MG-1140 is now named as an equal way.
- **RP-378, argued: it is finished, because the numbers can be worked out from the key and the input lists.** I did work
  them out, so the numbers are not lost. But the person has to do it, and no reason is given. The verdict stays. The try
  found the missing fixture row and the pairs without a record, which the first reading had not.
- **RP-514, argued: it is half finished**, since continuing from the stored step and failure codes work. True, and now
  said above. The central part, the comparison with the request, still has no caller. The verdict stays.

No verdict changed; two texts did.

## Outcome lines for the research ledger (proposed)

| Item | Outcome |
|---|---|
| RP-295 | needs-engineering: waits for MG-1126. Counted 534 documents on main at c5a5429958, limit 480; the live test is still not registered. |
| RP-377 | needs-engineering: needs a new id or an addition to MG-1140 for replays, order heard and consistency in `studio listen`; skipped and not rated items wait for MG-3980. |
| RP-378 | needs-engineering: waits for MG-3979; its planted fault needs a pool row used in part A, which the recorded fixtures lack. |
| RP-427 | owner: the safeguards exist or have ids (MG-2401, 1803, 1936, 2061); target values per part wait for the owner's corpus answers D1 to D10. |
| RP-448 | needs-engineering: waits for MG-3953. |
| RP-459 | needs-engineering: waits for MG-3975 and MG-3956. |
| RP-514 | needs-engineering: waits for MG-3958 and MG-3959; the smaller parts for MG-2173, 1980, 2595, 2109 and 2699. |
| RP-515 | needs-engineering: waits for MG-3978; a musician's own requirements have no id, advice: not now. |
| RP-533 | needs-engineering: waits for MG-3977, 2625, 2049, 1889 and 2043; the human song statistics on main hold no chord values. |
| RP-535 | needs-engineering: waits for MG-3963, with limits in MG-1466, 2047, 2636 and 2637; research can propose a human reference for MG-2030. |
| RP-536 | needs-engineering: transitions partly read both sides; fills wait for MG-1987; theme type check and copy baseline have no id, advice: not now. |
| RP-553 | needs-engineering: waits for MG-3966 and MG-4205; the other classes have pending ids. |

## Not checked

- Nothing was run in the program, so "still true" rests on reading, not on a failing case.
- The owner's answers for RP-295 and D1 to D10 were looked for only on the pages named; an answer given elsewhere would be
  missed.
- A gap can have an id under words that I did not try.

Scripts and lists: `C:/GIT/MidiGenesis-tmp/research-r/runs105/` (not in the repository).

## Second reading by the research lead (2026-12-23)

I read on main c5a5429958: the columns of the listening sheet and the sentence that allows replays (RP-377), the draw that skips a used row without a record (RP-378), the plan reader of the model comparison (RP-553, `src/evolution/comparative_benchmark.cpp`), and the empty table of human bands (RP-533). The human song statistics have no value for five chord measures, one more than the page looked up: 0 known of 22,202. The acceptance text of MG-1140 names neither replays nor the order heard. MG-1126 itself says that the live test for the document count is not registered. I did not count the 534 documents again, and the other rows rest on the helper's reading.

Decisions: replays and order go to engineering as an addition to MG-1140. The three small parts without an id are not worth building now, as the page advises.
