# Task success harness: scripted journeys on Studio 2.0

**Label: scripted automation of the UI; not a usability result.** Nothing here was observed with people. The numbers
describe how many interactions the studio as built needs for each journey under synthetic input, how often a step
failed, and how long the scripted run took on one loaded development host. They are not human task times, success
rates, satisfaction or learnability.

Tool: `task_success_harness` (tests/tools/task_harness), checker `scripts/task_success_check.py`, contract
[specs/552-mg-552-task-success-harness/contracts/task-success-report.md](../../../specs/552-mg-552-task-success-harness/contracts/task-success-report.md),
research notes [task-success-harness.md](../research/task-success-harness.md) (S930, S931; S430, S431, S432 reused).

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
timed runs: 0.96 (other checkouts were building), so the times carry heavy load. Interaction counts were identical in
every run.

| Journey | Steps | Primary | Clicks | Key chords | Typed chars | Dialogs | Completion rate | Step error rate | Expected refusals | Gap steps | Time ms median (min-max) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| first_song | 3 | 2 | 3 | 0 | 15 | 0 | 1.0 | 0 | 0 | 0 | 725 (634-1088) |
| edit | 4 | 2 | 2 | 5 | 0 | 0 | 1.0 | 0 | 0 | 0 | 675 (587-1013) |
| arrangement | 5 | 5 | 6 | 4 | 0 | 0 | 1.0 | 0 | 0 | 0 | 643 (626-655) |
| compare | 7 | 5 | 7 | 0 | 0 | 0 | 1.0 | 0 | 0 | 3 | 129 (129-134) |
| restore | 4 | 4 | 8 | 4 | 0 | 3 | 1.0 | 0 | 3 | 0 | 155 (150-208) |
| resume | 2 | 2 | 0 | 1 | 0 | 0 | 1.0 | 0 | 0 | 0 | 252 (240-433) |

Journey details: the edit journey clicks a visible note of the active track and presses Up; on this song no note of
the active track is in view after Ctrl+2, so the script first clicks the roll (a press on a context note selects
nothing) and presses X to fit the song (and would press Alt+Down to the next track while none is pressable). Restore
picks the first song version from the list; the oldest entry is the empty version the new workspace starts with.

Reading: the edit time includes the 500 ms autosave pause before the oracle sees the stored version; first_song
includes offline composing. Restore counts three expected refusals over three runs (the cancelled restore list changes
nothing). The resume reopen is counted as one primary launch step without pointer input.

## MG-553 new-user journeys (record `.autonomy/evidence/MG-553/new-user.json`)

Both journeys start from a first launch: fresh settings, no provider profiles, an empty credential store that counts
reads and writes, no audio device. Release, same host, 3 runs; busy fraction 0.97 before the timed runs.

| Journey | Steps | Primary | Clicks | Key chords | Typed chars | Dialogs | Completion rate | Step error rate | Expected refusals | Gap steps | Time ms median (min-max) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| new_user (default launch) | 7 | 5 | 4 | 3 | 32 | 2 | 1.0 | 0 | 3 | 3 | 861 (761-864) |
| new_user_workspace (workspace launch) | 5 | 4 | 2 | 1 | 15 | 0 | 1.0 | 0 | 0 | 0 | 964 (929-1031) |

Acceptance (every run): **no credentials required** - met on both paths (0 credential writes, no credential, key or
consent dialog, no network object; the store was read 6 times for status display). **Durable workspace before
composing** - met on the workspace launch (writable workspace, a non-empty SQLite database file in the song folder
(the file name is the storage adapter's choice) and a committed initial version
before the first compose click; the song became the next committed version, confirmed by a second reader); a **gap**
on the default first launch, where no in-app command creates a song workspace (owner MG-448) and the song is composed
into an unsaved legacy document until it is saved as a project file. The default path's saved file reopened with the
same song; its cancelled-save probe wrote nothing and kept the song.

## MG-554 professional journey (record `.autonomy/evidence/MG-554/professional.json`)

The song is the composer workbench fixture plan's three-track song (lock removed, finding F2). Release, same host, 3
runs; busy fraction 0.31 before the timed runs.

| Journey | Steps | Primary | Clicks | Key chords | Typed chars | Dialogs | Completion rate | Step error rate | Expected refusals | Gap steps | Time ms median (min-max) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| professional | 19 | 13 | 18 | 7 | 27 | 1 | 1.0 | 0 | 3 | 3 | 1211 (1172-1215) |

Steps: Ctrl+2; click a visible note of the active track, Up; Alt+Down to the next track; click the roll and X to fit
when its notes are out of view; click a note, Up; View > Composer workbench, Regions tab, bars 2-3 typed, request typed,
Show scope, Save; View > Composer workbench again (the AI composer's tab row scrolls and the Workbench tab is out of
view), Proposals tab, Generate; File > Export production MIDI into a folder.

Acceptance (every run): **all edits share one revision chain** - met: each edit is one new version on branch main
whose parent is the previous head, shown version = committed version. **No accidental inactive-track change** - met:
each edit changed exactly one note (+1 semitone) in the track that was active, nothing else. The region request was
stored (listed as saved) without a new version or a song change; the export wrote 4 MIDI files and changed neither the
song nor its versions; a second reader of the workspace saw the same song.

Generate is an **expected refusal** in every run: the manual edits detached the plan (plan state `detached`), so the
workbench disables Generate - finding F3 below. The candidate comparison panels remain a gap (MG-511).

## MG-555 guided journey (record `.autonomy/evidence/MG-555/guided.json`)

A guided song session on main with the 20-bar mode fixture song and its plan. **The agent side is a scripted MOCK**
(steps with method `mock`, no interactions, no provider): it finishes the song-wide tasks and stores three bass
candidates through the product's session and candidate services; the person's side uses the real Approvals tab of the
AI composer. Release, same host, 3 runs; busy fraction 0.12 before the timed runs.

| Journey | Steps | Primary | Clicks | Key chords | Typed chars | Dialogs | Completion rate | Step error rate | Expected refusals | Gap steps | Time ms median (min-max) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| guided | 17 | 11 | 14 | 15 | 0 | 0 | 1.0 | 0 | 3 | 0 | 336 (332-385) |

Steps: View > Composer workbench; the Approvals tab is out of view in the AI composer's tab row, so Ctrl+Tab seven
times; select the plan, Approve; MOCK agent; Refresh; reject candidate 2; Ctrl+Q; reopen; Approvals tab again (seven
Ctrl+Tab); approve candidate 1; candidate 3 is now listed as STALE and its approval is refused (expected refusal);
reject candidate 3.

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
draft. Release, same host, 3 runs; busy fraction 0.13 before the timed runs.

| Journey | Steps | Primary | Clicks | Key chords | Typed chars | Dialogs | Completion rate | Step error rate | Expected refusals | Gap steps | Time ms median (min-max) |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|---|
| autonomous | 16 | 12 | 13 | 13 | 1 | 2 | 1.0 | 0 | 0 | 3 | 235 (234-239) |

Steps: View > Composer workbench; Run policy tab (Ctrl+Tab), Autonomous, request limit 4 typed, Apply ("applies to 16
tasks when they start"); Run controls tab, Start; MOCK agent: four requests admitted (form, harmony, motif, bass s01;
one bass result staged on the draft), the fifth refused at the limit; Cancel, confirmation Yes ("4 done, 12
cancelled"); MOCK request after the cancellation refused; gap: the session's own Promote; Edit > Merge from branch,
source `draft-auto`, Prepare ("1 change will be taken; no conflicts"), Merge.

Acceptance (every run): **no main overwrite** - met: main unchanged after applying the policy, the run and the
cancellation; the person's merge added exactly one main version whose parent is the previous main head, with content
equal to the draft. **No unapproved provider calls** - met: 0 request intents before the run, 4 (= the limit) after it,
still 4 after the cancellation; the request at the limit and the request after cancelling were refused; no provider was
configured and no network object existed.

## Gaps (controls not reachable in the Studio 2.0 shell on this build)

| Journey | Step | Missing | Owner |
|---|---|---|---|
| compare, professional | candidate_comparison_panels | candidate browser, labelled before/after diff, side-by-side rolls and A/B audition (MG-497..MG-501); MG-511 merged as a comparison journey test without placing them in the shell | MG-511 |
| new_user | create_song_workspace | a command that creates a song workspace from a first launch (the MG-448 quick-start wizard "New song" is not wired into the shell) | MG-448 |
| autonomous | session_promote_control | the autonomous session's own Promote (the person's promotion decision recorded on the session); the person merges the draft with Edit > Merge from branch instead | MG-369 |

## Summary of all journeys (scripted automation; not a usability result)

| Feature | Journey | Acceptance conditions | Result in 3/3 recorded runs |
|---|---|---|---|
| MG-552 | first_song, edit, arrangement, compare, restore, resume | journeys complete; counts stable | completed (compare with 1 gap) |
| MG-553 | new_user, new_user_workspace | no credentials required; durable workspace before composing | met / met on the workspace launch, gap on the default launch |
| MG-554 | professional | all edits one revision chain; no inactive-track change | met / met |
| MG-555 | guided | main changes only when authorized; all decisions saved | met / met |
| MG-556 | collaborative | draft persists; main protected | met / met |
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
- **F2 (open, reported): the composer workbench cannot load a plan with a lock into a song workspace.** Loading the
  fixture plan (harmony `LOCK BAR 2`) through `ComposerWorkbench::loadPlanText` is refused with `ws.service.locked`
  ("lock changes need kind lock_change") because the change is committed as an ordinary edit. The compare journey's
  untimed precondition uses the same plan without the lock. Owner: workbench and workspace bridge (MG-329 area).

- **F3 (open, reported): after manual edits the workbench says no plan is stored.** Once roll edits detach the plan
  (plan state `detached`), the composer workbench disables Generate and shows "No plan is stored with this piece; load
  a plan to get proposals." The detachment and its reason (which the workbench reports as `workbench.plan_detached`
  when Generate is called directly) are not shown on that path, so a person is told to load a plan that the song
  still references. Owner: composer workbench (MG-293/MG-328 area).

- **F4 (open, reported): the Approvals tab hides why an approval was refused.** When a decision is refused (for example
  a candidate whose base is no longer the head of its branch), the panel writes "Not done: <reason>" and then refreshes
  the list, which replaces the status with the waiting count, so the reason never stays visible. Owner: approval inbox
  panel (MG-454).
- **F5 (observation): one approval makes the other waiting candidates of the same base stale.** The candidates touched
  disjoint bars, yet after one approval the others are refused (listed as STALE) rather than revalidated as a disjoint
  rebase; AutoCreator section 5 allows either, so this is recorded as the studio's current behaviour, not a failure.
  The person must reject (or ask for revision of) each remaining candidate. Owner: guided mode / conflict resolution
  (MG-365, MG-367).
- **F6 (open, reported): the studio's song view does not follow an approval made in the Approvals tab.** After the
  person approves a candidate, main has the new version (confirmed through the workspace service and a second reader),
  but the studio's own song view keeps showing the earlier song until the workspace is reopened: the approval commits
  through a separate document bridge and the studio document is not refreshed. A manual edit made at that moment would
  start from the earlier song (and should then be refused as stale by the compare-and-commit path; not exercised here).
  Owner: composer tabs / document bridge (MG-465, MG-327).

## Limitations

- Synthetic input has no visual search, reading or decision time and skips the operating system's input queue.
- The script knows where each control is; discoverability is not measured here (see MG-314 for the classic studio).
- Times come from a shared host under load; they are comparable only with later runs of the same harness on the same
  host and load, and the load is recorded with each report.
- Offline only; no provider is configured, and no network object may exist (checked in every run).
