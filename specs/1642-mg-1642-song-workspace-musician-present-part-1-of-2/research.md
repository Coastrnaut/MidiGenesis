# Research: MG-1642

## R1 Carry rule (AC-1)
- Decision: merge M on branch T carries V when `isAncestor(V, parent_k(M))` for some k >= 1 and not
  `isAncestor(V, parent_0(M))`. Computed for every merge record; links sorted by merge sequence.
- Rationale: matches "came in through the merge", excludes changes already on the target line.
- Alternatives: branch of the version only (the fail case: no source); walk at query time (slower, different results
  after extend).

## R2 Merge bases (AC-3)
- Decision: common ancestors C = ancestors(a) ∩ ancestors(b); bases = { c in C | no other d in C with isAncestor(c, d)
  and d != c }, ascending sequence. With one base this equals `nearestCommonAncestor`.
- Rationale: the standard "best common ancestor" set; a criss-cross gives 2.

## R3 Restored label (AC-2)
- Decision: the newest `workspace.restored` event names backup id and backup time (payload keys `backup`,
  `backupCreatedAt`); when its payload also says the source was a restored copy (the source database itself had an
  earlier restored event), the label says so. No event → "Original".
- Rationale: written by every restore on main; no new stored field.

## R4 Compare by id (AC-5)
- Decision: assert on `from_hash`/`to_hash` of `studio branch diff` and on `VersionDiff::fromHash/toHash`
  against each version's own content hash; name one version with `nameVersion` and compare by that name.
