# Contract: `midigenesis studio plan show` (MG-2441 addition)

Result object fields (unchanged): `revision`, `plan_state`, `plan_text` (when a plan exists), `detach_reason` (detached).

New, only when the plan is detached and at least one section length differs:
- `section_lengths`: array, in plan order, of `{ "section": <name>, "plan_bars": <int>, "song_bars": <int> }`;
- `updated_plan_text`: the reference plan text with those sections' BARS set to `song_bars` (left out when that plan
  would not validate).

When no length differs, the output is byte-identical to the MG-328 output. Exit codes unchanged; nothing is written.
