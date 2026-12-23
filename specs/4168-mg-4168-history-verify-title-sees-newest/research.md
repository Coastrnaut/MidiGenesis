# Research: history verify --title never leaves out a broken newest revision

## R1 Which files say what a title's newest revision is

- Decision: `pointers/<title>.json` (`revision` = the selected, newest verified pair; `prior` = the one before) and
  `trusted/<title>.json` (`revision` = the trusted original), as RevisionStore writes them (src/workspace/revision_store.cpp,
  `pointerJson`).
- Rationale: these are the title's own statements, written by the selection steps; a record's own title field is what
  a broken or foreign record cannot be trusted for.
- Alternatives: the journal (`journal/<title>.jsonl`): rejected, it is a log of past steps and may end in a torn line;
  scanning every record whose parent chain reaches the title: rejected, a broken record has no readable parent.

## R2 How the extra rows keep old output

- Decision: one id-sorted list; an intact named record is already a row, so nothing changes for intact titles.
- Rationale: FR-007 byte identity; the map is already sorted by id.
- Alternatives: a separate `anchors` array in the result: rejected, it changes the schema for every run.

## R3 Unsafe titles

- Decision: refuse titles that are empty, over 200 bytes, contain `/`, `\`, `:` or NUL, or are `.`/`..` (exit 2).
- Rationale: the title becomes a file name in the store; a path in it would read outside the store.
- Alternatives: reading with the raw title: rejected (path traversal).
