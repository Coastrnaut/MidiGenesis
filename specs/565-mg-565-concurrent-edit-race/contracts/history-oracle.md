# Contract: history oracle (MG-565, test)

After each run, on a fresh read-only connection, for main history oldest -> newest, version v with parent p:

1. `revisionMetadata(v).baseRevision == p` (committed on the then-current version).
2. operation `approval`: changed notes(p, v) == {bass bar 4} and v's bass bar 4 pitch == the suggestion's pitch; and p
   still holds the bass bar 4 value of the suggestion's original base (net change: an edit later undone does not count).
3. operation `manual_edit`: exactly one note changed.
4. operation `undo`: v's music == music of `revisionMetadata(v).target`.
5. version count == initial versions + successful commits of the run; integrity report empty.
