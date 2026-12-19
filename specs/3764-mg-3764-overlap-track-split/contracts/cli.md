# Contract: MG-3764

`midigenesis mgl decompile FILE.mid|FILE.mgproj [--notes] [--overlap-lanes] [--out FILE] [--json]`

- Default: no `<track>_overlap` track; standard error may carry
  `warning mgl.decompile.overlap_trimmed: <n> same-pitch overlapping note(s) were shortened to end where the next note of that pitch starts`
  and `warning mgl.decompile.overlap_merged: <n> note(s) starting with another note of the same pitch were left out`.
- `--overlap-lanes`: today's output; `note mgl.decompile.overlap: <n> same-pitch overlapping note(s) were moved to overflow lane track(s) <names>`.
- Exit codes unchanged.

Library: `decompile(c)`, `decompile(c, plan)`, `decompileMidi(bytes)` unchanged; new overloads take `DecompileOptions`.
