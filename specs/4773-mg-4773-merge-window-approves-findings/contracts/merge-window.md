# Contract: findings in the merge window (MG-4773)

- Under the conflicts: the text "The merged song would have these problems. Tick each one that you accept; Merge stores the song when all are
  ticked." and a list named "Problems of the merged song to accept", one checkable line per finding, for example "Parallel fifths between Lead
  and Harmony at bar 1, beat 2." Both are hidden when there is no finding.
- Merge with open lines: "Not merged: 2 problem(s) are not ticked. Nothing was written." The window stays open, the list gets the focus.
- `StudioDocument::commitMerge(staged, resolutions, label, error, approvedFindings)`: refused with `ws.merge.semantic` when a finding of the
  resolved merge is not among `approvedFindings`.
