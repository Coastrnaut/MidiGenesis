# Research: MG-1716

## R1 Current behaviour (probe on the slot build, before change)
- `mgl validate` 4-bar plan, `PATCH TRACK LEAD BAR 9 { VELOCITY 80 }`: exit 0 (not met).
- `PATCH TRACK NOSUCH BAR 1 {...}`: exit 5, `mgl.patch.unknown_track`; MCP mgl.validate ok false, same code (met).
- `mgl format X --out X`: writeTextAtomic replaces X (not met; read from code, cmdFormat has no same-file check).

## R2 Code for a patch beyond the song
- Decision: new code `mgl.patch.beyond_song`.
- Rationale: `mgl.patch.region` means "not a valid range" (static check without a composition); a valid range past
  the song is a different fault, and codes are never reused for a new meaning.
- Alternatives: reuse mgl.patch.region (rejected: changes its meaning).

## R3 Where
- Decision: the patch stage (applyPatches), which knows the composition length and already runs in the shared
  validation (checkPlan), MCP and compile; a `--base` project is measured by its own length.

## R4 Same file
- Decision: the CLI's existing same-file helper (file system identity), as other `--out` refusals in the CLI.
