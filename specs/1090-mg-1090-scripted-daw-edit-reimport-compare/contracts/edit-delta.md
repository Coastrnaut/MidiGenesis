# Contract: mg_oracle_daw_delta

`mg_oracle_daw_delta BEFORE AFTER EDIT [--ppq N]`
- EDIT: `none` or `TRACK:INDEX:FIELD:AMOUNT` (FIELD pitch|velocity|start|end, AMOUNT signed integer).
- Output: `edit agree` or `edit DIFFER - <d1>; <d2>`, then `edit delta: tracks=N notes=M differ=D`.
- Exit 0 agree; 1 difference, unreadable input or "not a schema 2 report"; 2 usage (bad EDIT, unknown track, index out of
  range, result out of MIDI range or end not after start).
- Writes nothing.

CTest `daw.edit_delta` prints `edit delta: OK (2 agree + 5 planted + usage)`.
