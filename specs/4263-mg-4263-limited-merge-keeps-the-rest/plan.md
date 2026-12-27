# Implementation Plan: A merge limited to a track or bars keeps the rest of the draft mergeable

**Branch**: `fix/mg-4263-limited-merge` | **Date**: 2026-12-23 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4263-mg-4263-limited-merge-keeps-the-rest/spec.md`

## Summary

`ws::commitMerge` recorded every merge with the draft as a second parent, so `stageMerge` refused the next merge of that
draft as `ws.merge.nothing`, and a newer draft version was compared with the merged one. A limited merge that leaves
something behind is therefore stored with one parent (approved by the lead, 2026-12-23), like the partial acceptance of
MG-508. One parent alone loses knowledge: nothing says any more what that merge settled. So the song itself carries one
record per limited merge (D22): the version of both sides at that merge and the items it settled. Every later merge, in
both directions, derives the common version of each item from the history plus these records. Workspaces with an older
full-parent limited merge, and limited merges without a record, are worked out from their stored versions (no rewrite).
The cleanup of drafts keeps any version that still has something left over.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)

**Primary Dependencies**: mg_core workspace (selective merge, merge numbers, merge action, document bridge, storage budget);
the studio CLI and the ws CLI; the MCP song-workspace tools; the Qt merge window

**Storage**: the song workspace store, unchanged format (no table, no schema version). The records are one entry,
`merge.decided`, in the metadata of the song of a version; the version itself is an ordinary one-parent version with the
scope `partial-merge <draft version> <scope>`. How older songs open: D23.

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
src/workspace/merge_numbers.cpp, include/.../merge_numbers.h  # merge.numbers only
include/midigenesis/workspace/merge_record.h, src/workspace/merge_record.cpp  # the record and the common version per item (D22)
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
tests/core_standalone/merge_rest_property_check.cpp  # made-up songs with random orders (D25)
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
- **D3** replaced by D22 (it kept a hash for "keep current" only, by draft version only).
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

- **D9** replaced by D22 (it moved a whole scope to the draft's value, so a later change on main in it could be lost).
- **D10 Chains in older workspaces (fault 2)**: `olderPartial` walks every full-parent merge of a version of the draft,
  newest first, collects each one's rest and uses the oldest base that is needed; it never returns at the first merge.
- **D11 Numbers in older workspaces (fault 3)**: the two comparisons of D4 get the numbers M stored in merge.numbers for N
  (KnownNumbers), so new notes of the draft keep their keys when main also added notes.
- **D12** replaced by D22 (`gone`).
- **D13 Decisions in the rest (fault 5)**: the whole-song comparison of D1 is filtered by the earlier decisions the same
  way as the conflicts, so a draft whose only left-over items are decided counts as merged completely.
- **D14 Limited promotion (fault 6)**: `commitPromotion` writes the record like `commitMerge` (shared helper).
- Smaller points: decided items are named (`decided_earlier` as {item, version}); `earlier_partial` lists only what this
  merge takes; an unclear item main set back is asked, not applied; the reply gets the `rest` summary; a locked item's only answer is not stored as decided; US4 scenario 1 uses the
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
  `left_behind_earlier`) whose preset answer is Take incoming. Keep current is stored in merge.decided, also
  by a complete merge where the notes alone could look unfinished (`complete`, D22), so the item does not return. The command line and MCP take the items as before.
- **D18 The song merged back into its draft (T045)**: after an older program's limited merge the draft version it joined
  is the common version, so the song's old value of a left-out item looked like a change and replaced the draft's without
  a word. `stageMerge` now runs `olderPartial` in that direction too and compares from its older base. A new-style record
  has one parent and needs nothing here. A merge that is already part of both sides is skipped, so a branch made after it
  is not asked again.
- **D19** replaced by D22: undo or restore takes the record away together with the notes. An older program's merge has no
  record that could go; its undo is MG-4371.
- **D20 Partial acceptance (T016)**: `acceptSelection` refuses every preview with a conflict, so no answer exists that it
  could store. No code; the tests prove the refusal and that earlier answers survive an acceptance.
- **D21 Export (T025, completes D6)**: every project-file writer goes through `projectTextWith` (src/core/project.cpp),
  which leaves merge.decided out; the export folder's composition.json does the same. The portable archive and backups are
  a copy of the database, and `--format json` is the stored version byte for byte (its hash is the version's score hash),
  so both hold it.

## One record per limited merge (2026-12-23, after the second independent reader)

- **D22 The record**: `merge.decided` holds a list of records (include/midigenesis/workspace/merge_record.h). A record names
  `into` and `from`, the version of main and of the draft just before that merge, and the items it settled: taken, answered
  in any way, or already the same on both sides. Tracks and notes are named by their numbers in `from`; an item `from` does
  not have is listed under `gone` with the number of the song that holds the record. Items outside the scope, and
  questions that only had "keep current" as an answer, are not in it.
  For a settled item, `from` is the newest version both sides have seen, so it is that item's common version in every later
  merge (`commonOfItems`); all other items keep the common version of the history. The merge then runs per item with the
  ordinary three-way rule. Where two versions that both sides know disagree, the item is asked.
  Why this cures the reader's faults at the root:
  1. *Undo of the second of two limited merges of one version*: each merge has its own record in its own song. The undo
     restores the song before it, which still holds the first record and not the second.
  2. *A later change on main overwritten*: the base is the draft's version at the merge of that item, not one version for the
     whole scope or for the whole draft, and the records of the other song are read too, so main merged into the draft and
     back compares each item with what both really knew.
  3. *Only "keep current" was remembered*: an answered item is settled whatever the answer was.
  4. *Main's number read as the draft's*: the record uses the draft's numbers and `merge.numbers` translates them.
  7. *A finished merge asked again*: a merge that leaves nothing open is stored with two parents, and where its
     notes alone could look unfinished (an answer with the common or a typed value, a later change of main that stood) also with
     `complete`; a lock flag is no difference. So the next merge says that there is nothing to merge.
- **D23 Older records**: nothing is converted and nothing is rewritten; songs are opened by the same code as before.
  (a) A full-parent limited merge of an old program: D4, D10, D11 as before. (b) A one-parent `partial-merge` version without a
  record (written on this branch before D22, or its record lost through a project file): the record is worked out again
  from its two versions, its scope text and `merge.numbers`; a version that cannot be read makes the merge `unclear`.
  (c) The hash map D3 wrote under the same key: its items count as answered with "keep current" for that draft version,
  and the next merge replaces the entry. (d) A program from before this feature ignores the entry, sees an ordinary version
  with one parent, and offers the settled items again: more questions, no loss.
- **D24 Names in the window**: the window names tracks and bars ("track 2 (Bass) bar 5"), never "note:57" (FR-004).
- **D25 Proof that the ways are complete**: `core.mg4263.merge_property` (400 made-up songs, fixed seeds, SC-009) keeps its
  own account of what each side knows and compares every merge with it. Limits named in its head: two branches; a new track
  is not undone.
- **D26 What a lock keeps out** (third independent reader, FR-010): a question that a lock left only "keep current" for, and a tempo,
  key or setting that a lock kept out, are part of the merge's `rest`, also when the whole draft was merged. So the existing rule
  for a rest applies without a second one: one parent, the item is not in the record, it is named (`locked`), the cleanup keeps the
  draft, and the next merge asks for it again while the lock stays and takes it after unlocking. The scope text is `whole song`
  then, so a lost record is worked out again as in D23 (b); locked questions are no answers there either. In a two-parent merge of an
  older program, a conflict kept because of a lock counts as left behind, not as decided. A lock that only the draft has
  (`lock_not_merged`) is not part of the rest: merges never carry locks over.
  Alternative, not chosen: keep two parents and remember the locked items beside them; every reader of the history would need that
  second rule.

## Known limits

- Undone complete merges and undone limited merges of older programs: MG-4371.
- A partial acceptance (MG-508) writes no record: a part the person set back is taken again later and named in `taken`.
- A whole track that an earlier merge left behind has no row in the window; it is taken, and the window says so.
- Three branches that merge each other crosswise can lead to a question too many; that no change can be lost there is not
  shown by a test.
- An answered item that someone later sets by hand to the value main had at that merge, while main went back to the common
  value, stays quiet, as in an ordinary three-way merge.
- "Active track only" in the window passes main's track number; when both sides count tracks differently it can point to
  another track of the draft. Nothing is lost; not changed here.

## Results

Nothing written after f7bb5c324d has been built or run. Filled after the first run.
