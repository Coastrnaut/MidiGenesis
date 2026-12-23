# Thirteen open items that say nothing about where they stand (R94, 2026-12-23)

Branch research-runs94, from origin/research/paper at fd673bdcdd.

## Plan (written 07:50 EST, before any finding was sorted)

What the ledger says before the work starts (read): RP-246 to RP-249 and RP-251 to RP-258 are not pending. Their status is
`superseded`, with the note "its findings are now in RP-259..RP-777 (field parent); dropped information-only rows per owner
2026-12-12". Only RP-290 is pending, and it has half an outcome. So the question changes from "what do these items hold?" to
"did every finding arrive somewhere, and is the place it arrived at still open or honestly closed?"

1. **Complete?** Join each row of the twelve tables in `docs/lab/paper/findings/` to the row map of the split
   (`docs/lab/idea-inventory/rp-split/full/rp-split-map.tsv`) and then to the ledger item of today. Count the rows with no line in
   the map, rows whose item no longer exists, and findings that were in the item at the split and are gone now.
2. **Dropped rows.** Information-only rows were dropped by the owner. Read those that hold a word of doubt or of a task (list of
   words fixed in the script before it runs) and a random sample of 30 of the rest per item (seed 1223). A dropped row that holds
   a real task is a loss.
3. **Closed items.** For every child item that is done or superseded, read its findings beside its outcome. A finding is
   *answered* only if the outcome or the page it names deals with it. Else it is open work, or held by another open item (named).
4. **Open items.** A finding in a pending child is held; a sample is read to see that the claim fits the row it came from.
5. **Papers.** While reading, note each finding with a number or a statement that a sentence of the papers contradicts. Quote both.
6. **Check of the method.** Ten findings called answered, chosen with seed 1223: look for the opposite.
7. **RP-290.** Look at where the twelve pages are today.

A row is "ran" when a script counted it, "read" when its text was read, "inferred" otherwise. At most 12 new rows are proposed.
