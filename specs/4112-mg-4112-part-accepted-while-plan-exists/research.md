# Research: MG-4112

## R1 Reproduction (2026-12-22 ~19:11 EST, slot 7, read-only drop build-proto-37b6567bed)

In the scratch folder, with the drop's midigenesis_ws.exe:

1. `import examples/morning_canon.mgl --into p4112`: one song, main at sequence 2.
2. `command p4112` snapshot.read: main `planState attached`.
3. `studio part alternatives --project p4112 --track 4 --start-bar 0 --end-bar 2 --n 1 --base-revision <head>`: exit 0,
   one proposal on branch part-2.
4. snapshot.read of part-2: `planState detached`.
5. `studio proposals accept <proposal> --base <head> --dry-run`: report `conflicts: [{identity plan, kind plan, reason
   plan_not_merged}]`; the proposal stays staged.

## R2 Cause

src/workspace/selective_merge.cpp:821-829: `planOf` builds "<state>:<plan hash>"; base and current give "attached:H",
the part alternative "detached:H"; `!(pi == pb) && !(pi == pc)` reports plan_not_merged. The candidate is detached because
`candidateEnvelope` (workbench_bridge.cpp:131) uses `envelopeWithScore` when the score holds no plan text, and the music
changed.

## R3 Decision: compare the plan, not its state

Decision: the conflict test uses a key per side: "none" without a plan, otherwise the plan blob's content hash. The
MergeValue shown in the conflict row (planHash "<state>:<hash>") is unchanged.
Rationale: "plans are never merged" (MG-384) is about plan content. The merged version's state is decided by
envelopeWithScore in step 5 on the current side, so no state is taken from the incoming side either way.
Alternatives: (a) treat a detached incoming plan as equal only when the music changed (rejected: the same thing, more
conditions); (b) recompile or re-attach the incoming plan (rejected: plans are never recompiled by a merge).

## R4 Cases (data-model.md)

| base | current | incoming | before | after |
|------|---------|----------|--------|-------|
| att:A | att:A | det:A (part alternative) | conflict | clean, result detached if the music changed |
| att:A | det:A | att:A | clean | clean |
| att:A | det:A | det:A | clean | clean |
| att:A | att:C (compiled after branching) | det:A | conflict | clean, the target keeps C |
| att:A | att:A | att:B (another plan compiled) | conflict | conflict (question kept) |
| att:A | att:C | att:B | conflict | conflict |
| att:A | att:A | none | conflict | conflict |

Added 2026-12-23 ("text:A" = no stored plan, the song carries plan A as text; a lock changes no row):

| base | current | incoming | before | after |
|------|---------|----------|--------|-------|
| text:A | text:A | det:A (a note edited in the draft) | conflict | clean, the target keeps A (detached when the music changed) |
| text:A | det:A | det:A (the second draft) | clean | clean |
| text:A | text:A | att:B or text:B | conflict | conflict |
| text:X that cannot be read | the same text | the same text | clean | clean |

## R5 Person's way

Command line: mg::wscli::run in process (as tests/workspace_qt/test_mg4113_save_check.cpp) on a song folder in a temporary
directory: import, part alternatives, proposals accept, proposals list, branch merge. Studio window: MainWindow with
`workspaceDir` set to a second imported folder (as test_mg4051), `promoteCandidateInteractive(<proposal>, "stage")`
(mainwindow.cpp:2627), then the document's plan status. Offscreen, no provider, no network.

## R6 Existing tests

- tests/core_standalone/workspace_selective_merge_check.cpp `checkPlanNeverMerged`: main compiles plan A, alt compiles
  plan B: still a conflict (row 5 of R4).
- tests/cli/studio/branch/studio_branch_stock_check.cpp:241-243 edits main by hand first to avoid this conflict; it keeps
  passing.
- tests/r6/e06 plants "plan_not_merged" codes in its own stand-in; not affected.

## R7 Second way confirmed (T001, same drop, 2026-12-22 ~19:18 EST)

On a fresh import (p4112b) the step 4 code at selective_merge.cpp:821-829 is unchanged on this branch, and
`studio branch merge --branch main --from part-2 --base-revision <head> --dry-run` reports the same single conflict
(`plan` / `plan_not_merged`, error ws.merge.conflicts). A stale `--base` on `studio proposals accept` gives exit 7,
ws.service.stale, nothing changed (analysis C1). The part alternative's result names the track (`track`, `name`) and the
proposal (`versions[0].id`, `candidate_branch`); the test picks the last track with notes from `snapshot.read` (U1).

## R8 How the proposal is marked accepted (T011)

src/cli/studio/studio_proposals.cpp:270-273: after the written merge succeeds, `cmdProposalsAccept` appends the
`kProposalAcceptedEvent` record with the new revision and sets the state to "accepted"; `studio proposals list` rebuilds
each proposal from those events (studio_proposals.cpp:98-108). No change is needed: once the plan question is gone the
existing path lists the proposal as accepted, which `backlog.mg4112.ac01_accept_on_command_line` reads.

## R9 Planted fault (T002)

`slot7-plant-4112.patch` in the slot's scratch folder (not committed): under `MG_PLANT_MG4112` the three keys are set back
to the shown values "<state>:<hash>", which is today's comparison. Expected with it: the three ac01 slots and case (a)/(d)
of the core check fail.

## R10 Locked bars and a plan carried as text (2026-12-23)

- `research.r6_e06_dry_run` on e16ba99584 (Mac): 3 of 3 merges refused with plan_not_merged. That commit has MG-3933 but not
  this feature. By reading: base and target "attached:H", draft "detached:H"; the lock list is in neither.
- Tried with the read-only drop build-proto-751711186f (neither MG-3933 nor this feature), scripts of the tests above: with
  bars locked before or after, both merges go through, because the lock had already detached the plan; with no lock, both are
  refused with plan_not_merged, for a song from a plan and for one from a project file.
- Same drop, a changed plan beside locked bars: refused with ws.plan.replace and "the notes you edited by hand", although no
  note was edited (research RP-790, item A). Cause: the lock detached the plan (repaired by MG-3933).

Decision: the plan text a song carries is its plan when no plan is stored. Rationale: `envelopeWithScore` turns exactly this
text into the stored plan, so both keys are equal without a rule of their own. Alternatives: store the plan already when the
project file is opened (rejected: stored versions of older songs would keep the fault); leave locks out of a key (nothing to
do: no key has them); narrow MG-3933 (rejected: not the cause).
