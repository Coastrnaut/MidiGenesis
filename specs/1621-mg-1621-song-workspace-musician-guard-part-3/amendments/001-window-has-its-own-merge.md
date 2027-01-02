# MG-1621 amendment 001: the merge window does not use the shared merge action

Date 2026-12-25. Found by the builder of MG-4773; recorded on the lead's instruction. converge.md is not edited.

converge.md line 10 says that the studio's "Merge from branch" reaches the same `runMergeAction`. It does not:
`MergeDialog::mergeNow` (src/gui/merge_dialog.cpp) calls `StudioDocument::commitMerge` (src/gui/document.cpp), which calls `ws::commitMerge`.
`runMergeAction` is reached by `midigenesis_ws merge`, `studio branch merge` and MCP `song.merge`.

What this means for MG-1621: FR-002 and FR-003 also hold in the window, because the refusal and the record are in `ws::commitMerge`. FR-001
(the list) and the approval were missing in the window; MG-4773 adds both.
