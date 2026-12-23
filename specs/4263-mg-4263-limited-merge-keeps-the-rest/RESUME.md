# MG-4263 resume note (2026-12-23 01:20 EST, slot 1, branch fix/mg-4263-limited-merge from 2545c2dbc6)

Done: specify (spec.md, checklists/requirements.md with every box open for a reader). The id is not bound yet: bind it
with mg_ledger after batch Q's gate records it (lead, 01:00).

Next, in order, each through the Skill tool, with a commit after each step:
1. clarify (decide: the fingerprint of an item's value, the reply field for `earlier_partial` and `unclear`, and the
   delete or archive wording for a draft with a rest).
2. plan + research: the storage rule as approved (one parent like MG-508's acceptPartial when a limited merge leaves a
   rest; merge.numbers entry of the draft version; new song entry merge.decided {version: {item key: value hash}}; a
   three-way check at staging for older full-parent limited merges). Callers: commitMerge
   (src/workspace/selective_merge.cpp:1071), runMergeAction (src/workspace/merge_action.cpp:236; CLI
   src/cli/studio/studio_branch.cpp:268, src/cli_ws/ws_cli.cpp:2285, proposals src/cli/studio/studio_proposals.cpp:217,
   MCP src/mcp/tools/song_workspace_tools.cpp:312 and src/mcp/studio/studio_toolsafety_propose.cpp:470), the window
   (src/gui/document.cpp:836, merge_dialog.cpp:113/171), promotion (src/workspace/candidate_promotion.cpp:62/71,
   src/gui/document.cpp:942), partial acceptance (src/orchestration/selective_acceptance.cpp:153 rememberCandidate,
   :217 acceptPartial), collaborative mode (src/orchestration/collaborative_mode.cpp:224, whole song, unchanged).
3. Point 6 survey, places found so far (to finish in research.md with file:line):
   - src/workspace/selective_merge.cpp:1046 `ws.merge.nothing` from ancestry (the fault itself).
   - src/workspace/storage_budget.cpp:144-145 cleanup keeps a version that is a merge parent (`merge_parent`); a draft
     version taken in part is no parent any more, so it must be kept as remembered by merge.numbers (new reason).
   - src/workspace/phrase_lineage.cpp:175 counts versions "leading" by ancestry.
   - src/cli/studio/studio_branch.cpp:92 branch list `archived` (no merged flag found yet); still to read: branch delete
     or archive commands, the history view (src/gui), ahead/behind (diff or info), the promotion state.
   - merge.numbers and the new merge.decided: check export (mgproj, MIDI, MusicXML), plan detach (commands.cpp:88-93
     detaches on any score change), and musical-change counts (MG-4159 settings list excludes merge.numbers).
4. checklist (boxes open), tasks, analyze; then tests first (planted: today's parent rule, empty names, the older
   check switched off, a decided item asked again), then code, then build and run only after batch Q's gate.
