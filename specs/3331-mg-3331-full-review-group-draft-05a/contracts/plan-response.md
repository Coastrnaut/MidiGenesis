# Contract: studio plan response (MG-3331)

`studio plan response --mgl PLAN --param density|energy|tension|velocity|swing --from A --to B [--section S] [--seed N]
[--input SONG | --project P --branch B] [--json]`

- Exit 0: the reply follows data-model.md. It also covers status `unavailable` (a compile failure at A or B), which is a
  report, not an error.
- Exit 2:
  - studio.usage.param;
  - studio.usage.value: out of range, with the message naming the requested value and the range;
  - studio.usage.same_value: from equals to.
- Exit 3, 4 or 5: as `studio plan diff` (unreadable plan, parse error, lint error).
- Writes no file and does not change the project head. No network.
