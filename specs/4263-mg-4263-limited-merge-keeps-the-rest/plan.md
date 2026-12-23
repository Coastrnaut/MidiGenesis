# Implementation Plan: A merge limited to a track or bars keeps the rest of the draft mergeable

**Branch**: `fix/mg-4263-limited-merge` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4263-mg-4263-limited-merge-keeps-the-rest/spec.md`

## Summary

`ws::commitMerge` (src/workspace/selective_merge.cpp:1071-1093) records every merge with the draft as a second parent, so
`stageMerge` (:1046) refuses the next merge of that draft as `ws.merge.nothing`, and the common version of a newer draft
version is the merged one. The fix, approved by the lead (2026-12-23): a limited merge that leaves a rest is recorded with
one parent, like the partial acceptance of MG-508 (`DocumentBridge::acceptPartial`, src/workspace/document_bridge.cpp:229),
and the song remembers the draft version (merge.numbers entry, MG-3559) and the conflicts the person decided
(`merge.decided`). The next merge then uses the old common version, sees the taken items as equal on both sides, takes
the rest, and keeps decided items. Workspaces with an older full-parent limited merge are recognised at staging time from
the three versions of that merge (no rewrite). The cleanup of drafts keeps any version with a rest.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)

**Primary Dependencies**: mg_core workspace (selective merge, merge numbers, merge action, document bridge, storage budget);
the studio CLI and the ws CLI; the MCP song-workspace tools; the Qt merge window

**Storage**: the song workspace store, unchanged format. New: one song entry `merge.decided` (JSON) in the metadata of the
version a limited merge writes; a one-parent revision with the scope string `partial-merge <draft version> <scope>`.

**Testing**: CLI script tests `backlog.mg4263.ac01..ac06` through `midigenesis_ws` (planted faults inside); a core check
for the storage rule and the older-workspace reconstruction (tests/workspace); the window test (mg_studio_tests,
offscreen); the cleanup check (storage budget); the existing `core.r6_studio_branch`, `gui.merge.*`,
`backlog.mg4159.*` and selective acceptance tests

**Target Platform**: Windows x64 (record); Linux and macOS build the same code

**Project Type**: desktop app plus CLI; the change is in the Qt-free core, the window only shows it

**Performance Goals**: one extra whole-song staging per limited merge; the older-workspace check reads at most the
merges between the common version and the target head (bounded by the history length)

**Constraints**: mg_core Qt-free; no new store tables or schema version; nothing written on a refusal; locks strict

**Scale/Scope**: about 5 core files, 2 window files, 1 CLI file, 4 test files, generated references if new fields or
codes appear

## Constitution Check

| Principle | Check |
|---|---|
| II Local-first, deterministic core | staging stays deterministic; the reconstruction reads stored versions only |
| III Durable workspace | no rewrite of history; old programs read the new versions (one parent, plain metadata) |
| IV Verified correctness | locks and "heard as before" apply to every rest item; unclear items are asked, not guessed |
| V Proportionate verification | one test per AC and per lead point, each with its planted fault, on the user's way |
| VI Honest quality | nothing old arrives silently (`earlier_partial` before the commit); never an empty left_out with a rest |
| Studio 2.0 human control | decided items stay decided; a target change since is a question; deletion of a draft with a rest needs a separate yes |

Gate: pass. Post-design: pass.

## Project Structure

```text
src/workspace/selective_merge.cpp     # stageMerge: whole-song comparison, rest, decided, older-workspace check; commitMerge: one parent when a rest stays
include/midigenesis/workspace/selective_merge.h  # StagedMerge gains rest, earlierPartial, unclear, decided
src/workspace/merge_numbers.cpp, include/.../merge_numbers.h  # merge.decided read/write (version -> item key -> hash)
src/workspace/document_bridge.cpp     # partialMerge commit (one parent, scope "partial-merge ...")
src/workspace/merge_action.cpp        # reply fields earlier_partial, unclear, rest; AC-4 scope check (track or bars missing)
src/workspace/candidate_promotion.cpp # commitPromotion with a limited scope: same rule
src/workspace/storage_budget.cpp      # cleanup reasons rest_not_merged, rest_unknown; losses named (D15, D16)
src/workspace/service.cpp             # the removal's second yes (D16)
src/workspace/plan_bridge.cpp         # sameMusic ignores merge.decided (D5)
src/core/project.cpp, src/export/package.cpp  # merge.decided left out of exports (D21)
src/gui/merge_dialog.cpp              # window: names the rest and earlier_partial; leaving one out = decided
src/gui/storage_dialog.cpp            # the second question of a removal (D16)
src/cli/studio/studio_storage.cpp     # new: studio storage cleanup (D16)
src/cli/studio/studio_branch.cpp      # help text; exit mapping of the new scope refusal
tests/cli/studio/branch/merge_rest.cmake  # new: backlog.mg4263.ac01, ac02, ac04, ac05, ac06
tests/cli/studio/branch/studio_branch_core_check.cpp  # storageCleanup
tests/core_standalone/merge_rest_check.cpp  # new core check (storage rule, mixed chains, reconstruction, unclear, decided hash)
tests/core_standalone/workspace_storage_budget_check.cpp  # cleanup keeps a draft with a rest
tests/gui/test_studio_merge.cpp, tests/gui/test_studio_storage.cpp  # the windows
```

## Decisions

- **D1 Rest test**: the same versions are staged once more without the scope; the limited merge is complete when every
  item that stage takes or asks is taken or asked by the limited one. Otherwise the items it misses are the rest.
- **D2 Record**: a merge with a rest is committed by a new `DocumentBridge::partialMerge` (one parent; kind `Approval` with
  an Approve decision as in MG-508, because the service refuses `merge` without merge parents and other kinds with them,
  src/workspace/service.cpp:550-555), scope `partial-merge <draft version> <scope text>`. The draft
  version gets an entry in merge.numbers (as `rememberCandidate` does, selective_acceptance.cpp:64-77) even when no number
  changed.
- **D3 Decided**: `merge.decided` = `{"<draft version>": {"<item key>": "<sha256 of the item's stored form>"}}`. A later
  stage reads every entry of a version that is an ancestor of the incoming one: an item whose incoming value hash equals the
  recorded one keeps the target's value and is listed as `decided_earlier`; otherwise it is staged as usual.
- **D4 Older workspaces**: each full-parent merge M on the target's line between the common version and the target head
  whose merge parent is a version N of that draft is checked, newest first (a chain of older limited merges is covered);
  for each such M that is not a `partial-merge`, the stage computes base0 = common version of M's first parent and N, and
  for each item: J changed (N≠base0), M kept its first parent's value (M=P1) and P1=base0 → rest, listed `earlier_partial`;
  N≠base0, P1≠base0, P1≠N, M=P1 → decided; M equal to neither P1 nor N, or a version unreadable → `unclear`, asked. If any
  rest or unclear exists, the stage uses base0 as base and these classes. Nothing is written by the check.
- **D5 Plan and music**: `sameMusic` (src/workspace/plan_bridge.cpp:79) compares the whole song text, metadata included,
  so a version that only adds merge.numbers counts as changed music and detaches an attached plan today. Lead ruling
  (2026-12-23): `withoutLocks` leaves out merge.numbers and merge.decided, beside the plan mirror (and beside MG-3933's
  locked bars and MG-4123's fitted words on fix/lyric-fit), so a merge that changes no music keeps the plan attached.
  Checked in tests/core_standalone/workspace_plan_bridge_check.cpp with a planted fault.
- **D6 Export**: the project-file export writes the whole song text (src/core/score.cpp:89 `toJson`), so merge.numbers is
  in exported .mgproj files today (named, unchanged); merge.decided is removed before export. MIDI and MusicXML write only
  declared song marks (src/midi/song_marks.cpp:16-99), so neither key appears there.
- **D7 Scope check (AC-4)**: a track id not in the target or draft, or bars beyond both songs' ends, is refused before
  staging with `ws.merge.scope` naming it (exit 2, its existing usage mapping).
- **D8 Cleanup**: `evaluate` (src/workspace/storage_budget.cpp:122-163) adds the reason `rest_not_merged` for a draft head
  whose version is remembered by any song as taken in part with a rest, or found by D4 as an earlier partial merge; a
  removal on purpose goes through the same plan with the lost items named and a separate confirmation code.

## Decisions after reader C (2026-12-23)

(setup_plan.py was not re-run: it copies the template over plan.md.)

- **D9 Taken parts (fault 1, lead rule)**: every partial-merge record on the target's line whose draft version N is an
  ancestor of the incoming version and not of the common version moves the common value of the parts it was allowed to
  take to N's value: the common score becomes the result of merging N into the common version under the record's stored
  scope (`partialScopeText` / `parsePartialRecord`, oldest record first). A later target edit of such a part stands; a
  later draft edit is taken or asked. Done in 01b9b0f4e9; the old-style records of D4 still need the same (fault 1, older
  workspaces: base0 for the parts M took must become N's value).
- **D10 Chains in older workspaces (fault 2)**: `olderPartial` walks every full-parent merge of a version of the draft,
  newest first, collects each one's rest and uses the oldest base that is needed; it never returns at the first merge.
- **D11 Numbers in older workspaces (fault 3)**: the two comparisons of D4 get the numbers M stored in merge.numbers for N
  (KnownNumbers), so new notes of the draft keep their keys when main also added notes.
- **D12 Removed items (fault 4)**: the fingerprint of an absent item is the fixed word `absent`, so a kept deletion is
  decided like any other value.
- **D13 Decisions in the rest (fault 5)**: the whole-song comparison of D1 is filtered by the earlier decisions the same
  way as the conflicts, so a draft whose only left-over items are decided counts as merged completely.
- **D14 Limited promotion (fault 6)**: `commitPromotion` writes merge.decided like `commitMerge` (shared helper).
- Smaller points: decided items are named (`decided_earlier` as {item, version}); `earlier_partial` lists only what this
  merge takes; an unclear item main set back is asked, not applied; the reply gets the `rest` summary; a full merge drops
  merge.decided entries of that draft; a locked item's only answer is not stored as decided; US4 scenario 1 uses the
  reason `left_out_by_earlier_merge`.

## Decisions of the last tasks (2026-12-23, written before any build)

- **D15 What the cleanup protects (T038, T039; replaces D8's rule)**: `leftOverOf` (src/workspace/storage_budget.cpp)
  follows every record on another branch that took a version of the draft in part (`partial-merge <version>`, the
  acceptance record `partial <version>` of MG-508, or an older program's full merge parent whose song differs) to the
  newest version of that branch and stages the draft against it (`draftRest`). Nothing left over in one of them: no
  reason. A rest: `rest_not_merged`. A version that cannot be read or compared: `rest_unknown`, protected in the same way.
  So a later complete merge clears the reason by itself; nothing is stored. Cost: one stage per draft taken in part, only
  when the cleanup list is opened or a removal is previewed (the budget figure does not compare).
- **D16 A yes of its own (T040)**: `previewCleanup` refuses such a draft with `ws.cleanup.left_over` unless
  `loseLeftOver` is set; the plan then names each loss (`CleanupPlan::losses`) and its code covers them. The studio asks a
  second question whose default is No. The command line gets `studio storage cleanup` (new; the window had no counterpart
  there): list, preview with `--drafts`, removal with `--confirm CODE`, and `--lose-unmerged` as the second yes.
- **D17 Leaving out again (T020)**: the window turns each `earlier_partial` item into a question (`askLeftBehind`, reason
  `left_behind_earlier`) whose preset answer is Take incoming. Keep current is stored in merge.decided. A complete merge
  after an older record (`StagedMerge::afterOlderMerge`) therefore keeps the draft's merge.decided entries instead of
  dropping them; otherwise the item would return at every merge. The command line and MCP take the items as before.
- **D18 The song merged back into its draft (T045)**: after an older program's limited merge the draft version it joined
  is the common version, so the song's old value of a left-out item looked like a change and replaced the draft's without
  a word. `stageMerge` now runs `olderPartial` in that direction too and compares from its older base. A new-style record
  has one parent and needs nothing here. A merge that is already part of both sides is skipped, so a branch made after it
  is not asked again.
- **D19 Undone limited merge (T046)**: a `partial-merge` record counts only while the target's current song still
  remembers that draft version in merge.numbers; after an undo or a restore to before it the song does not, the parts it
  took count as not taken, and a later merge brings all. An older program's record has no such mark: open, T049.
- **D20 Partial acceptance (T016)**: `acceptSelection` refuses every preview with a conflict, so no answer exists that it
  could store. No code; the tests prove the refusal and that earlier answers survive an acceptance.
- **D21 Export (T025, completes D6)**: every project-file writer goes through `projectTextWith` (src/core/project.cpp),
  which leaves merge.decided out; the export folder's composition.json does the same. The portable archive and backups are
  a copy of the database, and `--format json` is the stored version byte for byte (its hash is the version's score hash),
  so both hold it.
- Known limits: after a partial acceptance (MG-508) a part the person set back on the target is taken again by a later
  whole merge (D9 reads only `partial-merge` records; nothing is lost, the change is named in `taken`); a left-over item
  that gets another number later is offered again; a large rest gives the window as many rows.

## Results

Not built or run yet (batch Q's gate holds the machine). Filled after the build.
