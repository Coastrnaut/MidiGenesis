# Handoff to engineering from the ledger review of 2026-12-22

All findings come from reading `origin/main` 39b9708eaf; nothing was built or run. "Lead read it" means the research
lead also read the code lines. Each task's full text, acceptance and planted failure is in the named report. "No id"
rests on word searches of the ledger, so please check before allocating one.

## Wrong results a user can meet

| # | Finding | Where | Task | Lead read it |
|---|---|---|---|---|
| 1 | Instrument words match inside other words: "C sharp minor" contains "arp", so an arpeggio part is added and preset piano or chord parts can drop out | `src/ai/ai.cpp:762-763` | `rp-loop-e.md` T3 | yes |
| 2 | A key given only in the request text is replaced by the AI plan's key without a note; tempo and metre are compared, key is not | `src/orchestration/llm_song_plan.cpp:716` | `rp-loop-e.md` T2 | yes |
| 3 | The plan prompt tells the AI that FOLLOW and VARIATION have no effect; the compiler realises VARIATION and FOLLOW HARMONY | `src/orchestration/prompt_kit.cpp:55-58, 220`; `src/mgl/compiler.cpp:813, 987` | `rp-loop-i.md` E4 | yes |
| 4 | Clashes between parallel parts are computed, but the full-song compose drops the list | `src/orchestration/full_song_workflow.cpp:717` | `rp-loop-d.md` E1 | no |
| 4b | `applyGroove` moves only notes that start on a grid step. An upbeat grace note starts on the step and its main note 60 ticks later, off the grid, so swing_8th above amount 0.75 or shuffle above 0.5 puts the grace after its main note (320 against 300 at swing_8th 1.0, 480 ticks per beat). It needs ornamented phrase notes and one of these high amounts together; the lead's triage found no stock genre profile that does this. By code reading and arithmetic, nothing run (narrowed 2026-12-22) | `src/generators/rhythm_arrangement.cpp:56-72`; `src/generators/melody.cpp:454-463` | `rp-loop-g.md` | no |
| 4c | A song refined over MCP cannot be committed: neither `song.propose` nor `workspace.revise_song` takes the candidate that `evolve.refine_keep` stores | `src/mcp/tools/evolution_tools.cpp:948` | `rp-loop-h.md` | no |

## Checks that can mislead

| # | Finding | Where | Task | Lead read it |
|---|---|---|---|---|
| 5 | A campaign candidate that loses its melody metrics is not flagged, and the composite then reweights without them, so its score can rise | `src/evolution/campaign_guards.cpp:81-93`; `src/analysis/analysis.cpp:911-923` | `rp-loop-b.md` T2 | yes |
| 6 | The motif finder needs one constant pitch shift, so it misses returns moved along the scale, which our own motif tool writes | `src/analysis/metric_development.cpp:315, 365` | `rp-loop-f.md` | yes |
| 7 | An immediate repeat of a loop counts as a return of the hook, and no chance rate is shown | `src/analysis/hook_recurrence.cpp:517-526` | `rp-loop-f.md` | yes |
| 8 | The revision loop forgets resolved findings between steps | `src/orchestration/durable_critique.cpp:337-341` | `rp-loop-c.md` T1 (fits MG-2379) | no |
| 9 | `studio analyze --composite` and legacy `analyze` can give two composite scores for one song, but the help calls them equal | `src/cli/studio/studio_album_export.cpp:600, 1407, 1443`; `src/cli/main.cpp:985, 1096` | `rp-loop-a.md` | help text only |
| 10 | Six metrics give a normal-looking value when there is nothing to measure | `src/analysis/analysis.cpp:351, 372, 470, 477, 504, 509` | `rp-loop-a.md`; only `longform.energy_arc_fit` has an id (MG-1105) | partly |
| 11 | A plan inside a code fence counts as a failed plan in the comparison benchmark, and wrapping is never counted | `src/evolution/comparative_benchmark.cpp:527-543` | `rp-loop-h.md` | no |
| 12 | The factory record stores the MIDI hash with the chart's timing rules but not the MIDI writer or its version, and the chart preflight report stores neither, so a changed hash alone does not tell a new writer from a changed song. The benchmark is not affected by a new export version: its hash always uses export version 1, though its cell does not say so (corrected 2026-12-22) | `src/orchestration/factory_post.cpp:496, 501`; `src/cli/main.cpp:2852`; `src/evolution/comparative_benchmark.cpp:78, 860` | `rp-loop-h.md` | no |

Items 6, 7 and 10 are read by locked scores or reports. A changed result needs a new metric version (`@2`).

## Finished parts nobody can reach

The declared-scope check for agent saves, form inference, theme search, the engine rule report, the finished-song check
and the hard/soft rule report have no caller, or only a test, outside their own files (`rp-loop-d.md`, `rp-loop-e.md`,
`rp-loop-f.md`, `rp-guides-limits.md`).

## Rulings

- **MG-1140, loudness.** New listening packets match A and B by ITU-R BS.1770-5 integrated loudness and also log the RMS
  level. Packets already made keep their recorded RMS matching and are not redrawn; the manuscript's RMS sentences describe those.
- **MG-2015 AC-5 against MG-2016 AC-1.** Settle before building either. Research proposes: a revision is refused when a
  locked or stated fact breaks; a drop in any other metric is reported and does not refuse it.
- **Guides.** Exact old and new text for the out-of-date guide sentences is in `rp-guides-limits.tsv`.
- **Track roles in MIDI (E64).** All 39 metrics that E64 marked invalid moved only on the first export of a plan, mostly
  because the file loses track roles. `--song-marks` keeps them but is off by default. Research tested this on 2026-12-22
  (`e64-cause-check.md`): with marks, none of the 39 moved in 22 of 24 songs. Request: when a song goes back into
  MidiGenesis, keep the roles by default, or say on import that roles were guessed. The other two songs have overlapping
  notes of one pitch on a track; the export should report how many note lengths that changes.
- **Ledger lag.** These ids have code and tests on main but are still pending: MG-1233, 1263, 1270, 1400, 1409, 2072,
  3436 and 3496. The agents did not check every clause.

## Second set (groups j to t, 2026-12-22 afternoon)

Read at `origin/main` 39b9708eaf to f457162322; the rows marked "yes" were read again by the research lead at 4ed0625108.
Nothing was built or run. The ids MG-3930 to MG-3939 were checked first, and their gaps are left out here.

**Work that is lost or misreported**

| # | Finding | Where | Task | Lead read it |
|---|---|---|---|---|
| 13 | A plan edit is dropped if the person presses Save before approving: saving gives the editor a plan id, and the approval then takes the unedited AI plan | `src/gui/studio_shell.cpp:1199-1204`; `plan_editor_panel.cpp:347`; `ai_song_flow.cpp:393` | `rp-loop-q.md` Q1 | yes |
| 14 | Only title, key, tempo, metre, section names and bars reach the generation; edits to instruments, genre, mood, length and constraints do nothing, and nothing says so. A renamed section loses its energy and harmony | `src/composer/ai_song_flow.cpp:144-168` | Q2 | yes |
| 15 | A third tempo or metre typed in the editor is reset to the brief's or the plan's value | `src/gui/ai_song_flow.cpp:396-409` | Q3 | yes |
| 16 | The automatic album run always takes the first repairable fault; if that song is locked, faults on other songs are never tried | `src/composer/autonomous_album.cpp:570-612` | `rp-loop-m.md` ENG-1 | yes |
| 17 | The studio never saves its record of AI calls: only tests set `persistentAudit`, and `AuditStore::save` has no caller. The privacy guide says every exchange adds a row | `src/qt/provider_factory.cpp:422`; `src/qt/auditstore.cpp:105` | `rp-loop-o.md` 1 | yes |
| 18 | The AI panel ignores the stop reason: a cut answer shows as "Answered", an empty Create reply as "The AI declined" | `src/ai/api_verb_route.cpp:279-282`; `src/ai/verb_reply.cpp:571-574` | `rp-loop-p.md` T1 (beside MG-3939) | yes |
| 19 | Scores: a note of 1.25 quarters is written as a plain quarter with a longer duration, and triplets are not written as triplets | `src/export/package.cpp:228` | `rp-loop-j.md` 1 | yes, a run should confirm |
| 20 | MIDI export does not list part roles, section energy, motifs and chords as lost | `src/export/package.cpp:1300-1307` | `rp-loop-j.md` 2 | no |

**What a person is told about privacy and authorship**

| # | Finding | Where | Task | Lead read it |
|---|---|---|---|---|
| 21 | The guides promise private tracks and regions, but nothing in the product can mark one. The control is MG-1306; the text needs correcting now | `docs/guides/privacy-security.md:75, 285`; `ai-composer.md:1098` | `rp-loop-n.md` 1 | yes |
| 22 | Role tools can read any track and bar, while the settings page says only a summary is sent | `include/midigenesis/orchestration/song_tools.h:52-60`; `src/ai/consent/privacy_summary.cpp:44-47` | `rp-loop-n.md` 2; `rp-loop-k.md` E3 | yes |
| 23 | With the AI mark on, an export can say "no model-written version" for a song Claude wrote, because the chart is saved as the person's | `src/workspace/ai_provenance.cpp:24-25`; `src/gui/ai_verb_panel.cpp:600` | `rp-loop-k.md` E1, E2 | yes |
| 24 | The Claude Code consent text says nothing about what the provider keeps | `src/qt/cli_studio_route.cpp:229-240` | `rp-loop-n.md` 3 | no |
| 25 | Two guides describe an automatic resend after a rate limit that no shipped route makes | `docs/guides/ai-composer.md:884`; `privacy-security.md:33` | `rp-loop-o.md` 4 | no |

**Checks that can mislead**

| # | Finding | Where | Task | Lead read it |
|---|---|---|---|---|
| 26 | The album duplicate check says "clear" for a pair where nothing could be compared | `src/analysis/album/album_duplicates.cpp:277` | `rp-loop-m.md` ENG-4 | yes |
| 27 | The overlap screen starts in its weakest mode: `top` misses 100 of 160 planted copies, `combined` 20. MCP has no mode input | `src/analysis/originality_error_rates.cpp:13-15` | `rp-loop-l.md` ENG-1 | no |
| 28 | Reference notes given over MCP are read at 480 ticks per quarter without saying so | `src/analysis/originality_screen.cpp:82, 131` | ENG-2 | no |
| 29 | Metric cards do not show that a metric can be gamed; `melody.leap_recovery` reads "checked" and is excluded elsewhere as gameable | `src/analysis/metric_registry.cpp:245-247`; `range_profile.cpp:300-312` | `rp-loop-r.md` E1 | no |
| 30 | `studio album check` does not show whether songs keep the declared chord sequence | `src/cli/studio/studio_album_export.cpp:1054-1098` | `rp-loop-m.md` ENG-2 | no |
| 31 | On Linux and macOS a decimal-comma language setting may turn "92.5 BPM" into 92. This rests on memory of Qt's behaviour; the test decides | `src/cli_ws/main.cpp:54`; `src/composer/brief.cpp:297` | `rp-loop-s.md` E1 | no |

Suggested order: 13 to 16, then 21 and 22 (guide and settings text first), 17, 18, 23, then the rest.

**Also:** `docs/mgl/README.md:246` says `VARIATION` is only recorded, but the compiler applies it. `docs/lab/songwriter-guide.md:38`
says tool use is not measured yet; the corrected text is on `research/paper`. MG-2826 AC-1 is recorded as pass, but the
studio's last message does not name roles that fell back offline (`rp-loop-p.md` T4). Code on main, ids still pending:
MG-1234, 1235, 2704, 2825 and 3008.

**Deviation 23, proposed addition for `deviations.md` (the lead appends it):** "2026-12-22: the Claude half of the lost MG-286 cell
record exists as a test fixture, `tests/fixtures/r6/spend_safety/mg286/cells.jsonl`, sha256 838bf158..., equal to the X8 input
hash. Its counts equal the published Claude counts (12 and 42 accepted after one and two repairs; 14 and 41 with tools; 86 tool
calls). The Qwen half stays lost."

**From groups p, u and RP-313:** the Claude keys window still shows the past end date of 2026-12-12 and does not say that only the validation tool
uses these keys (`src/gui/keys_panel.cpp:131-134`; `rp-loop-u.md` E1, lead read it: yes). `arrangement.section_contrast` compares section averages
only, so its card should say "density between sections, not inside them" (`rp211-metric-falsification-residue.md`, case C13).

**From group v (ledger, no code):** the registered results of E02, E04, E11, E14, E17, E41, E47 and E59 have been on main since 2026-12-12, but MG-783, 770,
782, 777, 785, 798, 803 and 815 are still pending, and later ids such as MG-3411 say the run was not done. Compare each result with its acceptance, then
record it or correct its note, so nobody runs it again (`rp-loop-v.md`).

**From the P-768 run (96 songs, build d68d11025a):** `phrase_sentence` and `phrase_compound_period` reuse their motifs well with `unit_bars` 1 and 2. With 3 bars
the recurrence is under 0.70 in 21 of 24 songs, with 4 bars in 2 of 24 (`rp582-rp768-rp539-runs.md`). Suggested: a minimum in the
engine test for each size, or a note in the engine text that three-bar units repeat less. Not a fault by itself; nobody has listened.

**From group w (documents):** commit cf1b87619f (2026-12-15) removed four document checks: the live document count, the MG-1185 wording check, the typed-pattern census
and the moved-path check. That fits decision 97, which removes history checks, but it leaves the limit of 40 documents without a check: the group counted about 523
on main. Please confirm it was meant, or put the count test back under MG-1126. Two small text fixes can go in now (W-05 in `docs/README.md:261`, W-09 in
`fast-gate-plan.md:87`), one belongs to the Mac session (W-10), and seven belong with MG-1164, whose page list misses `scripts/experiments/README.md` and
`fast-gate-plan.md` (`rp-loop-w-patches.tsv`). `studio_theory_fixtures.cpp:114-116` still opens three contract files under `docs/lab`, so those can't move yet.

**From group x and the runs of 2026-12-22:**
- `git worktree remove` deletes ignored `out/` folders without a word, songs included, and `cmake/agent_slot.cmake:89` cannot see them (`rp-loop-x.md`, E1; no owning id).
- MG-2141 looks finished on main but is still pending: confirm it in the gate log and record it. MG-2101 should also ask that the secret check reads the rejoined archive.
- `cli-backend-runbook.md:14, 31, 32` still says the studio never uses the command-line backend (`rp-loop-x.md` has the text).
- RP-522 confirmed: in 24 exported scores 236 of 9,358 rests have a wrong written value, all in 5 songs, and 0 of 23,430 notes. Tasks 1 and 2 of `rp-loop-j.md` stand.
- `songs/index.csv` names the model's sample number `engine_seed`; a clearer name would prevent a wrong rebuild (`rp-loop-y.md`, last section).

## Rulings for engineering's specs (2026-12-22)

By code reading at 4ed0625108; only the MG-3373b cases were run afterwards.

**MG-2269, the brief's progression field: store and check it, do not send it.** FR-007 stays as written. Every finding
says that the field is not sent to the planner, so a differing bar is not read as the planner ignoring a request. Sending
it is a separate feature with its own MG id and a new prompt version. The present prompt stays byte-identical, and songs
made with the new version are labelled and not pooled with earlier ones.

**MG-3373b, transition usage (reading of CX015-0133 as quoted in the MG-3373 spec; research has not read the source row).**

- *Usage:* section boundaries with at least one device present (thinning, sweep or ramp, `analysis::transitions`), divided
  by all boundaries. Counts per device, and for a ramp its kind (velocity or density), are given beside it.
- *Contrast:* `longform.transition_smoothness`, unchanged. It needs at least three sections and sees only the note density
  of whole sections. A section whose density stays between its two neighbours can change without changing the value.
- *Against what:* the same song in the other mode, paired boundary by boundary. Never another song, a genre value or a
  target. If the boundaries differ, or there is none, the result is undefined, with the reason.
- *No direction is better,* and there is no new registry row and no CHART term.
- *Planted cases:* (1) The same file twice: no observed change. (2) The densest section thinned at the same positions in
  every bar, leaving no rising or falling line and no uneven bar: smoothness changes, devices do not. (3) In the last bar
  before a boundary the average velocity over all tracks rises, from flat, over at least three beats with notes: a ramp
  appears, smoothness is exactly the same. (4) One note moved, outside the last two bars before a boundary, onset count
  kept: neither changes. Planted failure: a note deleted in the last bar of a section that is not between its neighbours
  in density must be reported as a change.
- *Known gaps:* the detectors say "evaluated" for sweep and ramp even in a silent bar or a bar of two beats, so "could not
  happen" is not told apart from "did not happen". No command or MCP tool reports the devices yet; this feature has to
  add one.
- *Checked 2026-12-22, 14:33* on 22 hand-written songs (`rp640-rp641-planted-songs.md`, part A; build 49b6103a98): the four
  cases hold under the conditions above, and the first, shorter wording of this ruling did not name them. Smoothness was
  measured by the program; the devices came from a Python copy of the three rules.

**MG-1833, wire-log field names: use the names the paid-run tool writes** (`tests/tools/real_validation.cpp:1221-1300`),
not the kit's `attempt_id`, `model_requested` and `model_served`.

| Needed | Row and field |
|---|---|
| which call | `id`, the same in the `dispatch` and the `result` row |
| requested model | `model` in the row with `event` = `dispatch` |
| served model | `response_model` in the row with `event` = `result` |
| effort | written by no version of this tool; a `dispatch` row may carry an optional `effort` |

- *Effort* is checked from the recorded command line (`--effort`), like the timeout. If the command line does not state it,
  the report says so and the rule is not passed. If a dispatch row has an `effort` (the 400-song study's reader,
  `scripts/experiments/study400/extract_profile.py`, already accepts it), it must equal the registered value too. AC-2 needs a wording note, because it says the wire log holds the effort.
- *Served model* must equal the registered served id exactly, without prefix matching.
- A `result` with `ok` false and no `response_model`, or a `dispatch` without a `result`, has an unknown served model: list
  it as not checked, never as a match. `refused` rows were never sent and are counted separately. Other events are skipped.
- `tests/fixtures/r6/spend_safety/mg286/wire.jsonl` is a committed file in this format (334 dispatch and 334 result rows).
- *A second format has the same file name:* the full-song records also write a `wire.jsonl`
  (`src/orchestration/fullsong_records.cpp:463-485`), without `event` and without model names. Refuse it as malformed input;
  never read it as a log without mismatches.

## Added 2026-12-22, 14:36 (planted songs, `rp640-rp641-planted-songs.md`)

Each was run twice by the agent and once more by the research lead, build 49b6103a98 (not gated).

| Finding | Where | Test |
|---|---|---|
| `studio melody recurrence` contradicts itself for a theme moved along the scale: the place is found and marked "moved in scale", but `return_match` is 0.571 | `src/analysis/hook_recurrence.cpp:251` compares semitones only | a `DIATONIC 2` return gives a match of 1.0 in scale steps |
| `groove.complementary_coverage` gives a bass that plays every note with the kick, 60 ticks late, the same 0.333 as a true interlock; 59 ticks late gives 0 | rounding to the sixteenth grid, `src/analysis/metric_rhythm.cpp:73` | say so in the measure's description; change no value (a changed result needs a new metric version) |

## Added 2026-12-22, 14:40 (repair and fresh start, `rp629-repair-vs-fresh-2.md`)

Build 49b6103a98 (not gated); the code is the same on `origin/main` for both.

| Finding | Where | Test |
|---|---|---|
| `regenerate_phrase` loses a note that a compile at the same seed plays: when a pitch starts again while it still sounds, the second note is dropped. The compile keeps it, and the MIDI export shortens the first note instead | `src/mgl/transaction.cpp`, `replaceRegion` (`clash`); engine `pad_evolving_sparse` | plan main-15, track PAD, bars 1-8, seed 9001: the repaired bars have 33 notes, the compiled ones 34 (missing: pitch 87 at tick 960). Both should be equal |
| `studio auto revise` returns a song without the pad and bass guard, although the project it started from has it on | `src/orchestration/revision_arms.cpp:125` and `:182` compile with default options, which leave the guard off | import a plan (`pad_bass_guard` is "on"), run `auto revise`, export: the setting should still be "on" |

**Placed by the lead, 2026-12-22 14:43 (not built yet):** dropped note MG-4039; pad and bass guard MG-4040; return match in scale
steps MG-4041 (a second value, `return_match` stays as it is; research agrees); coverage description MG-4042; command for
the transition devices (MG-3373b ruling) MG-4038. MG-2652 stays pending with the warning about offline engines.

## Added 2026-12-22, 16:15 (saved versions, `rp545-rp457-saved-versions.md`)

Build 49b6103a98 (not gated). The two places in the code are the same on main at 96831a8055.

| Finding | Where | Test |
|---|---|---|
| A new part made with `studio part alternatives` cannot be accepted while the song still has its plan: `studio proposals accept` ends with exit 7, `plan_not_merged`, although nothing else changed. Making the part detaches the plan, and every difference in plan state counts as a conflict with only one possible answer | `src/workspace/selective_merge.cpp:829`, `src/workspace/merge_conflicts.cpp:115` | import a plan, make one alternative for bars 1 to 4 of a track, accept it with `--base HEAD`: accepted, plan shown as detached. A plan that was really changed on both sides must still be a conflict |
| Saving from the command line gets slower with every version: a one-note edit at 50,000 notes took 2.3 s at the start and 9.6 s after 200 versions (second run 2.5 and 7.3 s; busy machine). By reading, each write first hashes every stored object | `src/cli_ws/studio_host.cpp:172` | the time of an edit must not grow with the number of versions. The check itself must stay: a damaged older version is still refused or named, see MG-4049 |
