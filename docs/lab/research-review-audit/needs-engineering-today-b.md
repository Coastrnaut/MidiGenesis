# Is "needs engineering" still true? Part b (2026-12-23)

Eleven items of the research ledger say that something is missing in the program. All eleven gaps still exist on main
c5a5429958, but ten need no new number: an engineering id is already open for them. One (RP-622) needs a new id for a part
that no id covers. No item is finished as a whole.

Everything here is **read**, not run: code and public docs of main c5a5429958, the engineering ledger copy of 09:11 EST and
the list of reserved ids (up to MG-4389). Work files: `C:/GIT/MidiGenesis-tmp/research-r/runs106/`.

## Verdicts

| Item | What the person cannot do or is not told | Verdict | Open ids |
|---|---|---|---|
| RP-602 | Which metric values rest on a guessed key or guessed chords | part finished | MG-3976 |
| RP-609 | Which form the sections really have, and which later sections are the same, moved or changed | part finished | MG-3970, MG-1966, MG-2292, MG-3875 |
| RP-618 | Which notes a lock will cover; a changed release velocity passes a full lock | waits | MG-3955, MG-3982, MG-3928, MG-3931 |
| RP-622 | How rewritten bars join the bars that were kept | **new id**, rest waits | MG-3972, MG-2062 |
| RP-631 | That two parts written side by side, or merged, clash | waits | MG-3954, MG-2182, MG-2618 |
| RP-639 | Which kinds of return a motif report never looks for | part finished | MG-3970, MG-3963, MG-1885, MG-2042, MG-2055, MG-3027 |
| RP-655 | Against what a metric value should be read | waits | MG-3976, MG-1886, MG-1891, MG-2068 |
| RP-663 | That the AI plan replaced the key or length written in the text; the genre is never compared | waits | MG-3949, MG-3960, MG-3959 |
| RP-678 | That a chorus became a verse, or that an instrument was added | waits | MG-3958, MG-3959, MG-3960, MG-3963, MG-3978 |
| RP-753 | Which excerpts were rated weak | waits | MG-3980 |
| RP-771 | Why a lab cycle failed | part finished | MG-3981 |

Count: waits 6, part finished 4, new id 1, finished 0. "Not worth building" applies to two parts only (RP-618, RP-753).

## The new task

**T1. A rewrite of chosen bars shows how it joins, on every route (RP-622).**
- Evidence: MG-3972 covers `studio part alternatives` only. Three other routes rewrite bars and say nothing about the join:
  Regenerate selection in the window (`src/generators/scoped_write.cpp:184-194`: position, bars read, notes added and removed),
  the MCP tool `generator.apply` (`src/mcp/tools/generator_tools.cpp:406-422`: note counts), and the AI section edit
  (`include/midigenesis/ai/verbs.h:139-144`: sounding notes, pedal and bends at the edge, but no pitch jump, density step or
  shared chord tones). `joinDiagnostic` has no caller (`src/generators/region_context.cpp:170`).
- Change: after MG-3972, show its values for both edges in these three places. Information only; nothing is refused or sorted.
- Test: one song and one rewrite with a leap of 11 semitones at its end; each route shows 11 there, equal to the value of
  MG-3972. At the start or end of the song the edge is "unknown", never 0. Notes and seeds stay byte-identical.
- Planted fault: one of the three routes left out. The test must fail and name the route.
- Priority: low to medium. Instead of a new id, MG-3972 could be widened; the lead decides.

## Sentences for ids that are already open

These ids cover their item, but not the whole acceptance text. One sentence each is enough.

| Id | Gap in its text | Sentence to add, with planted fault |
|---|---|---|
| MG-3976 | AC-3 names the catalogue and the MCP catalogue, not the reports that print values. `studio analyze seeds` prints only `evidence_status` beside a value (`src/analysis/registry_report.cpp:167`) | Reports that print metric values also give `depends_on` and `baseline`, or name the command that shows the card [planted: a value report without either] |
| MG-3980 | Its scope promises brief and seed, but the key does not hold them for part B: a pool row has only lane, file and hash (`include/midigenesis/analysis/listening_draw.h:26-28`, `src/cli/studio/studio_listen.cpp:568-581`). AC-1 does not ask for them | A weak excerpt also gives its build, and brief and seed where the pool names them, else "not recorded" [planted: an empty field] |
| MG-3981 | Nothing about lines with almost no leaps. In cycle c06 (`tests/fixtures/lab/cycles/c06_lead_leap_band/report.md`) `contour_flat` at 0.0196, under the lower limit 0.0313, stands at rank 7, above lines that leap a little too much | A candidate under the lower leap limit is marked "almost no leaps", for lead, pad and bass [planted: the mark for lead only] |
| MG-3970 | A changed return has only a similarity number, and nothing says that the chorus is the verse again | Each return is named exact, moved or changed; a chorus with the letter of a verse is named [planted: a changed return called exact] |
| MG-3963 | `studio melody recurrence` finds a theme in place, moved, and at half or double speed (`include/midigenesis/analysis/hook_recurrence.h:2-6`). Its note does not say that inversion, retrograde and a new rhythm are not searched (`src/analysis/hook_recurrence.cpp:626`). MG-3970 asks this of the theme search only | The report lists what it did not search [planted: a retrograde return, no hit, no such line] |
| MG-3982 | Asks for notes only; the item also asks for metadata | The preview also names what else is held (controllers, chords; instrument, tempo, metre and key in these bars) and that the track's name and mute are not [planted: the list of notes alone] |
| MG-2182 AC-3 | Asks for the clash, not for silence when there is none | A compatible pair of merged edits gives no finding; the test prints false and missed findings [planted: every parallel edit reported] |

## Evidence per item

**RP-602.** Finished: every registered metric is reported and counted (MG-667, passed; `cli.analyze_all_metrics`). The
melody-only chord-tone ratio exists (MG-1248, passed; `src/analysis/metric_literature.cpp:356`). Campaigns, plain and staged,
use the guards (MG-671, passed; `src/evolution/campaign_guards.cpp:88`). The A4/G4 line itself is tested on the MCP region
guard (`tests/core_standalone/melody_guards_check.cpp:275-281`); campaigns use the same limit of 0.5 for interval entropy, but
I found no test that sends that line through a campaign. Open: `MetricCard` has no field for "rests on"
(`include/midigenesis/analysis/metric_registry.h:59-66`).

**RP-609.** The old reason is partly out of date. Returns of a theme or hook, with bars and shift, are shown by `studio melody
recurrence` (MG-3831, passed), and cadences at phrase ends by `studio theory check` (MG-753, passed). For whole sections it is
still true: `inferForm` is called by its test only (`src/analysis/form_inference.cpp:43`). Phrase-end signs: MG-1966 AC-5.
The bar of a return: MG-2292 AC-4. How a theme changes can be written in the plan today (`DEVELOPMENT`, `TRANSFORM`,
`docs/mgl/grammar.md:215-218`), and so can a cadence bar (`:167`).

**RP-618.** Release velocity is in none of the comparisons (`src/core/region_locks.cpp:87` and `:117`,
`src/orchestration/lock_check.cpp:62`, `src/workspace/version_diff.cpp:49-60`). The lock panel shows no notes
(`src/gui/region_lock_panel.cpp`). The same edit over several routes: song folders are checked; songs without a folder are not
on every route (MG-3928, MG-3931). Pinned rules that are checked again: time and edit locks (MG-1559, passed). Not worth
building: reporting a change that was taken back; see row 10 of `lost-tasks-1223.md`.

**RP-622.** See T1. Finished parts: planned fills and pickups leave all notes outside their windows unchanged
(`tests/core_standalone/transitions_toggle_check.cpp`, check 2), and new versions of chosen bars leave the notes outside
unchanged (`tests/core_standalone/part_proposals_check.cpp:179-185`), so the kept edges of a bridge stay.

**RP-631.** The clash list is filled (`src/orchestration/parallel_roles.cpp:577`), and the full-song run copies only job results
(`src/orchestration/full_song_workflow.cpp:721-724`). An ordinary merge knows crossing voices, parallel fifths and
octaves, and a chord-fit drop (`src/workspace/merge_conflicts.cpp:296-301` and `:349`), no minor ninth. After both ids pass,
research still owes one offline count of false and missed findings.

**RP-639.** Finished: moved, inverted and rhythm-changed returns are found and six decoys are not (MG-3046, passed). Open:
`searchTheme` has no caller; both chord readings (MG-2042 AC-3), a long note inside a phrase (MG-3027) and masking (MG-2055
AC-3). The present masking message compares median pitches and gives them (`src/orchestration/orchestrator.cpp:176-178`), but does
not say that timbre was not looked at.

**RP-655.** Same missing fields as RP-602. MG-3976 accepts "not measured" as judge error; the item asks for a measured error. So
MG-3976 alone does not finish it: a measurement on our own output is research's part.

**RP-663.** `toPlanBrief` reads tempo and metre from the text, not key or length (`src/composer/brief.cpp:635-651`). The plan's key
is taken without a word when the field is empty (`src/orchestration/llm_song_plan.cpp:740`; the ledger text of MG-3949 says
:716). Genre is always "not checked" (`src/orchestration/plan_report.cpp:225`).

**RP-678.** Each falsifier has a place now:

| Falsifier | Today | Test or id |
|---|---|---|
| "75/150 BPM" is shown for confirmation | Should be read as 150 and shown as stated (inferred from `src/composer/brief.cpp:287-405` and `src/ai/ai.cpp:511-573`); 75 is not mentioned | No test with this text found |
| Invented instrument is reported | Fails | MG-3960 AC-2 |
| Unrelated A sections report no return | Passes in the library | `evaluation.form_inference`; route MG-3970 |
| A literal loop is not development | Fails: a loop counts as a return | MG-3963 |
| One changed property fails one check | Tempo, key and metre only | MG-3978 |
| Missing chorus makes the song incomplete | Fails: `checkRequestedForm` has no caller | MG-3958, MG-3959 |
| Uncertain send is neither refused nor done | Kept apart and refused on resume | `tests/cli/studio/song/song_cli_check.cpp:223` |

No falsifier was run on a named build, as the acceptance asks.

**RP-753.** Only "garbage" excerpts are listed (`src/cli/studio/studio_listen_sheet.cpp:298`). The other half of the acceptance,
an entry in the findings list for each weak excerpt, is a work rule. It needs no program.

**RP-771.** Finished: raw semitones beside the band (MG-1265, passed). The reviewer's label is kept with every promoted preset
(`src/generators/discovery_lab.cpp:948`), and the reviews say "implementing agent (autonomous run, not owner approval)" (read:
c05). It cannot stand in the cycle report, because the review is written after it. Open: verdict, nearest miss and blocking
target (`src/generators/discovery_lab.cpp:768`).

## Method check: the opposite argued for three items

Drawn with seed 1224: RP-609, RP-618, RP-655.

| Item | The opposite, argued | What changed |
|---|---|---|
| RP-609 | "Finished: returns are shown." True for themes and hooks since MG-3831, false for sections | Changed from "waits" to "part finished"; the old reason is corrected |
| RP-618 | "MG-3955 and MG-3982 finish it." The item asks for the same edit on every route, and songs without a folder are open | MG-3928 and MG-3931 added; the sentence on metadata added |
| RP-655 | "MG-3976 finishes it." It allows "not measured", and its test does not cover the reports with values | Verdict stays; research's part is named, and a sentence for MG-3976 added |

## Outcome lines for the ledger

- RP-602: part finished (list, melody ratio, guards); waits for MG-3976
- RP-609: part finished (theme and hook returns, MG-3831); sections wait for MG-3970, phrase ends MG-1966, return bar MG-2292
- RP-618: waits for MG-3955, MG-3982, MG-3928, MG-3931; change-and-restore report rejected with reason
- RP-622: waits for MG-3972 and a new id for the window, MCP and AI edit (task T1)
- RP-631: waits for MG-3954, MG-2182 AC-3, MG-2618; then one offline count by research
- RP-639: part finished (returns and decoys, MG-3046); waits for MG-3970, MG-3963, MG-2042, MG-2055, MG-3027, MG-1885
- RP-655: waits for MG-3976; measured judge error stays with research
- RP-663: waits for MG-3949, MG-3960, MG-3959
- RP-678: falsifiers mapped; waits for MG-3958, MG-3959, MG-3960, MG-3963, MG-3978; then one run on a named build
- RP-753: waits for MG-3980; the findings entry is a work rule, no program needed
- RP-771: part finished (semitones, reviewer label); waits for MG-3981

## Not checked

- No build, test or command was run. "Passed" is the state in the engineering ledger.
- Whether an open id is already built on a branch. Only main was read.
- "No caller" rests on a word search for the function name in `src/` and `include/`.
- Ids were searched by word (joins, seam, clash, phrase end, return, retrograde, lock, leap, reviewer, hypothesis, weak,
  baseline and others). An id with quite different words could be missed.
- The longer "findings" lists of the items (listening comparisons, blind tests) were read, but not judged one by one.

## Second reading by the research lead (2026-12-23)

I searched main c5a5429958 for the four functions said to have no caller: `joinDiagnostic`, `inferForm`, `checkRequestedForm` and `searchTheme` occur outside their own files only in tests. I read the code for RP-618 (no release velocity in the note comparison), RP-622 (the text of a selection proposal), RP-655 (`evidence_status` only), RP-663 (tempo and metre are read from the text, the key is taken from the plan) and RP-753 (three fields per pool row), and `plan_report.cpp` for the genre. All are as the page says. I read the acceptance texts of MG-3972, 3976, 3980 and 3982 and agree with the sentences to add. The other rows rest on the helper's reading.
