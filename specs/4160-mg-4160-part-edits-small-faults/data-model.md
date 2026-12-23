# Data model: MG-4160

- **FillPlan.paramsLeftOut**: list of PARAM names, plan order (std::map order = name order), empty when none.
- **TxOp.params** (in memory): optional full PARAM map for AdjustTrack; unset = PARAMs untouched (old route).
- **Fill receipt** (`mgl fill` JSON): `paramsLeftOut` array, written only when not empty.
- **Compile option** `--seed-keys`: `name` (default) | `position`; anything else is a usage error (exit 2).
- **Warning** `mgl.compile.part_renamed`: "part N is <new> here but <old> in the base song; its engine notes are drawn
  again (renamed or replaced). Compile with --seed-keys position from the first compile to keep notes across renames."
