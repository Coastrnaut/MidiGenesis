# Task success harness: scripted journeys on Studio 2.0

**Label: scripted automation of the UI; not a usability result.** Nothing here was observed with people. The numbers
describe how many interactions the studio as built needs for each journey under synthetic input, how often a step
failed, and how long the scripted run took on one loaded development host. They are not human task times, success
rates, satisfaction or learnability.

Tool: `task_success_harness` (tests/tools/task_harness), checker `mg_repo_check task-success`, contract
[specs/552-mg-552-task-success-harness/contracts/task-success-report.md](../../../../../../specs/552-mg-552-task-success-harness/contracts/task-success-report.md),
[research page](../../../../../../specs/552-mg-552-task-success-harness/research.md) (S930, S931; S430, S431, S432 reused).

## Method

Each run opens the real studio window (Studio 2.0 shell, offscreen platform) on a new song workspace folder (real
SQLite) with temporary settings, an empty credential store, no audio device and no network. Preconditions are prepared
untimed by direct calls (a stored song, extra versions, a plan). The timed part delivers QTest mouse and key events to
the real controls and answers modal dialogs inside their own event loop. Oracles read the committed workspace state,
including a second read-only reader of the workspace database. Counts follow MG-303/MG-314: clicks, key chords,
keystrokes (Shift counted), typed characters, dialogs answered, primary actions. A run is `completed`,
`completed_with_gaps` (a step whose control is not in the shell yet is recorded, never faked) or `failed`.

## MG-552 base journeys (record `.autonomy/evidence/MG-552/task-success.json`)

Release, Qt 6.11.1, Intel Core i9-14900K (32 logical processors), 3 runs per journey. Host busy fraction before the
timed runs: 0.78 (other checkouts were building), so the times carry heavy load. Interaction counts were identical in
every run. Re-recorded after the 2026-12-01 follow-ups (Compare dock, plan lock), see "Follow-up re-recording" below.

| Journey | Steps | Primary | Clicks | Key chords | Typed chars | Dialogs | Completion rate | Step error rate | Expected refusals | Gap steps | Time ms median (min-max) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| first_song | 3 | 2 | 3 | 0 | 15 | 0 | 1.0 | 0 | 0 | 0 | 630 (626-632) |
| edit | 4 | 2 | 2 | 5 | 0 | 0 | 1.0 | 0 | 0 | 0 | 624 (623-702) |
| arrangement | 5 | 5 | 6 | 4 | 0 | 0 | 1.0 | 0 | 0 | 0 | 661 (652-685) |
| compare | 12 | 11 | 14 | 0 | 0 | 0 | 1.0 | 0 | 0 | 0 | 336 (319-377) |
| restore | 4 | 4 | 8 | 4 | 0 | 3 | 1.0 | 0 | 3 | 0 | 141 (121-172) |
| resume | 2 | 2 | 0 | 1 | 0 | 0 | 1.0 | 0 | 0 | 0 | 358 (312-366) |

Journey details: the edit journey clicks a visible note of the active track and presses Up; on this song no note of
the active track is in view after Ctrl+2, so the script first clicks the roll (a press on a context note selects
nothing) and presses X to fit the song (and would press Alt+Down to the next track while none is pressable). Restore
picks the first song version from the list; the oldest entry is the empty version the new workspace starts with.
Compare loads the fixture plan with its harmony lock (F2 fixed), generates, compares and approves a workbench proposal,
then opens View > Compare candidates, opens a stored candidate (two scripted MOCK candidates are an untimed
precondition), reads its labelled differences and hears side B of the A/B pair, which takes the studio's single
transport (oracle).

Reading: the edit time includes the 500 ms autosave pause before the oracle sees the stored version; first_song
includes offline composing. Restore counts three expected refusals over three runs (the cancelled restore list changes
nothing). The resume reopen is counted as one primary launch step without pointer input.

## MG-553 new-user journeys (record `.autonomy/evidence/MG-553/new-user.json`)

Both journeys start from a first launch: fresh settings, no provider profiles, an empty credential store that counts
reads and writes, no audio device. Release, same host, 3 runs; busy fraction 0.19 before the timed runs (re-recorded
after the follow-ups).

| Journey | Steps | Primary | Clicks | Key chords | Typed chars | Dialogs | Completion rate | Step error rate | Expected refusals | Gap steps | Time ms median (min-max) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| new_user (default launch) | 12 | 5 | 12 | 1 | 40 | 1 | 1.0 | 0 | 0 | 0 | 262 (257-264) |
| new_user_workspace (workspace launch) | 5 | 4 | 2 | 1 | 15 | 0 | 1.0 | 0 | 0 | 0 | 449 (436-459) |

Acceptance (every run): **no credentials required** - met on both paths (0 credential writes, no credential, key or
consent dialog, no network object; the store was read 6 times for status display). **Durable workspace before
composing** - met on the workspace launch (writable workspace, a non-empty SQLite database file in the song folder
(the file name is the storage adapter's choice) and a committed initial version
before the first compose click; the song became the next committed version, confirmed by a second reader) and **met on
the default first launch** through File > New song... (MG-448 follow-up): title and description typed in the wizard,
offline composer kept, the location proposed from the per-user wizard draft (an untimed precondition holding only the
run folder, so typed counts do not depend on the temporary path), Start planning now unchecked, Create song; the
workspace was durable before the first compose click and the song became its next committed version. The earlier
default-launch path (compose into an unsaved song, then save a project file, with a cancelled-save probe) is no longer
part of this journey.

## MG-554 professional journey (record `.autonomy/evidence/MG-554/professional.json`)

The song is the composer workbench fixture plan's three-track song, with its harmony lock (finding F2 fixed). Release,
same host, 3 runs; busy fraction 0.64 before the timed runs (re-recorded after the follow-ups).

| Journey | Steps | Primary | Clicks | Key chords | Typed chars | Dialogs | Completion rate | Step error rate | Expected refusals | Gap steps | Time ms median (min-max) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| professional | 24 | 19 | 25 | 7 | 27 | 1 | 1.0 | 0 | 3 | 0 | 1489 (1367-1491) |

Steps: Ctrl+2; click a visible note of the active track, Up; Alt+Down to the next track; click the roll and X to fit
when its notes are out of view; click a note, Up; View > Composer workbench, Regions tab, bars 2-3 typed, request typed,
Show scope, Save; View > Composer workbench again (the AI composer's tab row scrolls and the Workbench tab is out of
view), Proposals tab, Generate; View > Compare candidates, Candidates tab, open a stored (scripted MOCK) candidate,
Differences tab, A/B tab, Hear B; File > Export production MIDI into a folder.

Acceptance (every run): **all edits share one revision chain** - met: each edit is one new version on branch main
whose parent is the previous head, shown version = committed version. **No accidental inactive-track change** - met:
each edit changed exactly one note (+1 semitone) in the track that was active, nothing else. The region request was
stored (listed as saved) without a new version or a song change; the export wrote 4 MIDI files and changed neither the
song nor its versions; a second reader of the workspace saw the same song.

Generate is an **expected refusal** in every run: the manual edits detached the plan (plan state `detached`), so the
workbench disables Generate and now names the detachment and its reason (finding F3 fixed). The candidate comparison
panels are reached through the Compare dock (MG-511 follow-up); no gap remains.

## MG-555 guided journey (record `.autonomy/evidence/MG-555/guided.json`)

A guided song session on main with the 20-bar mode fixture song and its plan. **The agent side is a scripted MOCK**
(steps with method `mock`, no interactions, no provider): it finishes the song-wide tasks and stores three bass
candidates through the product's session and candidate services; the person's side uses the real Approvals tab of the
AI composer. Release, same host, 3 runs; busy fraction 0.67 before the timed runs (re-recorded after the follow-ups).

| Journey | Steps | Primary | Clicks | Key chords | Typed chars | Dialogs | Completion rate | Step error rate | Expected refusals | Gap steps | Time ms median (min-max) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| guided | 17 | 11 | 14 | 15 | 0 | 0 | 1.0 | 0 | 3 | 0 | 965 (896-1116) |

Steps: View > Composer workbench; the Approvals tab is out of view in the AI composer's tab row, so Ctrl+Tab seven
times; select the plan, Approve; MOCK agent; Refresh; reject candidate 2; Ctrl+Q; reopen; Approvals tab again (seven
Ctrl+Tab); approve candidate 1 (the studio's song view and revision show the approved version at once: oracle, F6
fixed); candidate 3 is now listed as STALE and its approval is refused (expected refusal, F5) with the reason kept in the
status after the list refresh (oracle, F4 fixed); reject candidate 3.

Acceptance (every run): **main changes only when authorized** - met: main kept its version through plan approval, the
MOCK agent's three candidates, both rejections, the close and reopen and the refused stale approval, and advanced by
exactly one version with the person's candidate approval. **All decisions saved** - met: read from the workspace
database at the end: plan approve, candidate reject, candidate approve, candidate reject, all by the person; the two
waiting candidates and the earlier decisions survived the reopen.

## MG-556 collaborative journey (record `.autonomy/evidence/MG-556/collaborative.json`)

A collaborative song session on draft branch `draft-1` (created from main) with the mode fixture song and plan. **The
agent side is a scripted MOCK** (method `mock`, no provider): per milestone it finishes the planned tasks and, for bass
tasks, stores a candidate and stages it on the draft through the product's collaborative staging. Release, same host,
3 runs; busy fraction 0.60 before the timed runs.

| Journey | Steps | Primary | Clicks | Key chords | Typed chars | Dialogs | Completion rate | Step error rate | Expected refusals | Gap steps | Time ms median (min-max) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| collaborative | 20 | 14 | 16 | 15 | 0 | 0 | 1.0 | 0 | 0 | 0 | 898 (784-925) |

Steps: View > Composer workbench; Approvals tab (Ctrl+Tab), approve the plan; Run policy tab, Collaborative, Suggest
stage milestones (four: Foundation, Parts, Arrangement, Review), Apply; MOCK agent finishes Foundation; Approvals tab,
Refresh, approve Foundation; MOCK agent works Parts (three bass results staged on the draft); Ctrl+Q; reopen; Approvals
tab, approve Parts. Arrangement and Review stay unapproved (partial approval).

Acceptance (every run): **draft persists** - met: the draft held its starting 2 versions plus the 3 staged results;
its head and the session's staged results read from the workspace database were identical before closing and after
reopening. **Main remains protected** - met: main's head and version count were identical at all eight checks, from the
plan approval to the approval of the second milestone after the reopen.

## MG-557 autonomous journey (record `.autonomy/evidence/MG-557/autonomous.json`)

An autonomous song session on draft branch `draft-auto` with the mode fixture song and plan. **The agent side is a
scripted MOCK and nothing is sent**: before each simulated provider request it asks the product's autonomy admission
and, only when admitted, writes the request intent the dispatcher journals before sending; it stages bass results on the
draft. Release, same host, 3 runs; busy fraction 0.52 before the timed runs (re-recorded after the follow-ups).

| Journey | Steps | Primary | Clicks | Key chords | Typed chars | Dialogs | Completion rate | Step error rate | Expected refusals | Gap steps | Time ms median (min-max) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| autonomous | 13 | 10 | 11 | 13 | 1 | 2 | 1.0 | 0 | 0 | 0 | 441 (416-453) |

Steps: View > Composer workbench; Run policy tab (Ctrl+Tab), Autonomous, request limit 4 typed, Apply ("applies to 16
tasks when they start"); Run controls tab, Start; MOCK agent: four requests admitted (form, harmony, motif, bass s01;
one bass result staged on the draft), the fifth refused at the limit; Promote draft... in the Run controls tab,
confirmation Yes (MG-369 follow-up); Cancel, confirmation Yes; MOCK request after the cancellation refused. The session
is promoted before cancelling because a cancelled session is closed and the mode authority refuses to promote a closed
session (its draft would then be merged with Edit > Merge from branch).

Acceptance (every run): **no main overwrite** - met: main unchanged after applying the policy and the run; the
person's promotion added exactly one main version whose parent is the previous main head, with content equal to the
draft, recorded as the session's promotion decision and shown by the studio at once; main unchanged after the
cancellation. **No unapproved provider calls** - met: 0 request intents before the run, 4 (= the limit) after it,
still 4 after the cancellation; the request at the limit and the request after cancelling were refused; no provider was
configured and no network object existed.

## Gaps (controls not reachable in the Studio 2.0 shell on this build)

None in the re-recorded runs. The three gaps of the first recording were closed by follow-ups of their owning features
(2026-12-01, docs/lab/engineering/rounds/round3/migration.md "Follow-up amendments"):

| Journey | Step (first recording) | Now | Owner |
|---|---|---|---|
| compare, professional | candidate_comparison_panels | View > Compare candidates opens the Compare dock (MG-497..506 panels; A/B through the single transport) | MG-511 |
| new_user | create_song_workspace | File > New song... opens the MG-448 quick-start wizard | MG-448 |
| autonomous | session_promote_control | Promote draft... in the AI composer's Run controls tab | MG-369 |

## Summary of all journeys (scripted automation; not a usability result)

| Feature | Journey | Acceptance conditions | Result in 3/3 recorded runs |
|---|---|---|---|
| MG-552 | first_song, edit, arrangement, compare, restore, resume | journeys complete; counts stable | completed |
| MG-553 | new_user, new_user_workspace | no credentials required; durable workspace before composing | met / met on both launches |
| MG-554 | professional | all edits one revision chain; no inactive-track change | met / met |
| MG-555 | guided | main changes only when authorized; all decisions saved | met / met |
| MG-556 | collaborative | draft persists; main protected | met / met (recorded before the follow-ups; not re-recorded) |
| MG-557 | autonomous | no main overwrite; no unapproved provider calls | met / met |

## Findings while scripting

- **F1 (fixed in MG-552): Edit workspace crash after a stored edit.** In a song workspace the document shows a pending
  edit until the autosave stores it, then shows the stored score, another object with the same content and no
  `changed()` signal. The layered roll kept pointers into the pending song and painted from freed memory: switching to
  the Edit workspace after a stored edit crashed in `TimeMap::ticksPerBar` (grid painting). `LayeredRollEditor` now
  rebinds the view when the shown song object changes on a save-state change; regression test
  `tests/gui/test_roll_commit_rebind.cpp` (fails without the fix: the view still points into the freed pending song).
  The fix is outside the planned file list; it was needed because the edit journey could not run, and it is a
  use-after-free in normal editing (any stored edit followed by a repaint of the roll).
- **F2 (fixed in the MG-328 follow-up): the composer workbench could not load a plan with a lock into a song workspace.** Loading the
  fixture plan (harmony `LOCK BAR 2`) through `ComposerWorkbench::loadPlanText` is refused with `ws.service.locked`
  ("lock changes need kind lock_change") because the change is committed as an ordinary edit. The compare journey's
  untimed precondition used the same plan without the lock. Fixed: `compilePlan` stores the compiled music
  (`mgl_compile`) and then the plan's locks as the person's lock change (`lock_change`); the journeys load the plan with
  its lock.

- **F3 (fixed in the MG-328 follow-up): after manual edits the workbench said no plan is stored.** Once roll edits detach the plan
  (plan state `detached`), the composer workbench disables Generate and shows "No plan is stored with this piece; load
  a plan to get proposals." The detachment and its reason (which the workbench reports as `workbench.plan_detached`
  when Generate is called directly) are not shown on that path, so a person is told to load a plan that the song
  still references. Fixed: the workbench says the plan is detached, gives the reason and how to compile it again;
  Generate stays unavailable (expected refusal).

- **F4 (fixed in the MG-454 follow-up): the Approvals tab hid why an approval was refused.** When a decision is refused (for example
  a candidate whose base is no longer the head of its branch), the panel writes "Not done: <reason>" and then refreshes
  the list, which replaced the status with the waiting count. Fixed: the reason stays first in the status until the
  person acts (Refresh, a decision, a comparison); the guided journey checks it.
- **F5 (observation): one approval makes the other waiting candidates of the same base stale.** The candidates touched
  disjoint bars, yet after one approval the others are refused (listed as STALE) rather than revalidated as a disjoint
  rebase; AutoCreator section 5 allows either, so this is recorded as the studio's current behaviour, not a failure.
  The person must reject (or ask for revision of) each remaining candidate; the refusal now shows its reason (F4).
  Owner: guided mode / conflict resolution (MG-365, MG-367); unchanged by the follow-ups.
- **F6 (fixed in the MG-465 follow-up): the studio's song view did not follow an approval made in the Approvals tab.** After the
  person approves a candidate, main has the new version (confirmed through the workspace service and a second reader),
  but the studio's own song view keeps showing the earlier song until the workspace is reopened: the approval commits
  through a separate document bridge and the studio document is not refreshed. A manual edit made at that moment would
  start from the earlier song (and should then be refused as stale by the compare-and-commit path; not exercised here).
  Fixed: `StudioDocument::followCommittedHead()` after every Approvals-tab decision and session promotion; the guided
  and autonomous journeys check that the studio shows the new version.

## Follow-up re-recording (2026-12-01)

After the follow-ups the MG-552, MG-553, MG-554, MG-555 and MG-557 records were recorded again (Release, 3 runs each,
same host, the busy fractions above); MG-556 was not re-recorded (its journey did not change). Times are not comparable
with the first recording: the host load differed and several journeys gained steps. While the Release suite ran tests
in parallel, one counts-only smoke run failed once in the edit journey because the workspace open progress dialog
(MG-550, shown when opening takes longer than 500 ms) appeared under load; the serial rerun passed. This is a harness
sensitivity to host load, not a product change.

## Limitations

- Synthetic input has no visual search, reading or decision time and skips the operating system's input queue.
- The script knows where each control is; discoverability is not measured here (see MG-314 for the classic studio).
- Times come from a shared host under load; they are comparable only with later runs of the same harness on the same
  host and load, and the load is recorded with each report.
- Offline only; no provider is configured, and no network object may exist (checked in every run).
