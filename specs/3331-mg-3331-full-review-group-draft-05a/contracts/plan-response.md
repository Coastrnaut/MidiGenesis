# Contract: studio plan response (MG-3331)

`studio plan response --mgl PLAN --param density|energy|tension|velocity|swing --from A --to B [--section S] [--probe]
[--seed N] [--input SONG | --project P --branch B] [--json]`

- Exit 0: the reply follows data-model.md; without `--json` its `text` is printed. It also covers status `unavailable` (no song
  at A or B), which is a report, not an error.
- Exit 2, before anything is compiled:
  - studio.usage.param;
  - studio.usage.value: no number, or out of range, with the message naming the requested value and the range;
  - studio.usage.same_value: from equals to;
  - studio.usage.section: the plan has no such section, or the control is not set per section (density, velocity, swing);
  - studio.usage.no_line: the control changes no line of the plan (swing without `--probe`, velocity without a drum part).
- Exit 3, 4 or 5: as `studio plan diff` (unreadable plan, parse error, lint error).
- `--probe` adds the test part of `studio plan set --probe` to both plans.
- Writes no file and does not change the project head. No network.
