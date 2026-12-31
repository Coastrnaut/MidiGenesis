# Contract: findings in the merge window (MG-4773)

- Under the conflicts: the text "The merged song would have these problems. Tick each one that you accept; Merge stores the song when all are
  ticked." and a list named "Problems of the merged song to accept", one checkable line per finding, for example "Parallel fifths between Lead
  and Harmony at bar 1, beat 2." Both are hidden when there is no finding.
- Merge with open lines: "Not merged: 2 problem(s) are not ticked. Nothing was written." The window stays open, the list gets the focus.
- `StudioDocument::commitMerge(staged, resolutions, label, error, newNumbers, approvedFindings)`: refused with `ws.merge.semantic` when a finding of the
  resolved merge is not among `approvedFindings` with the same key and the same sentence.
- The window's own new preparation (MG-5350) keeps a tick by the same rule; with a finding left open it stores nothing and says that the branch
  has a new version.
- A changed answer keeps a tick only where key and sentence are both the same.
- A change of source, scope or bar numbers after Prepare empties the lists and disables Merge; the window shows its first text again.
