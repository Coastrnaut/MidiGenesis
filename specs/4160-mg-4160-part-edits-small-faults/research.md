# Research: MG-4160

## R1 How the fill leaves PARAMs out
- Decision: an in-memory `TxOp::params` (optional map) that AdjustTrack applies as the track's whole PARAM map; the fill's
  first op sets the filtered map, the restore op sets the original map. Not parsed from or written to patch JSON.
- Rationale: the patch format must not change (brief: no MGL schema change); only `mgl fill` builds this transaction
  (only caller of `planFill`: src/cli/mgl_cli.cpp:983), so nothing stores it.
- Alternatives: refuse early naming the PARAM (allowed by AC-1 but the fill would still not work); widen the semantic
  check to ignore unknown PARAMs (would hide real plan errors).

## R2 Where R becomes a rest
- Decision: in `replaceMotif` (all patch and tool routes reach it) and in the MCP tool's own pre-check.
- Rationale: plan text writes `R` (format.cpp:227); the stored motif keeps `r`, so stored projects replay unchanged.
- Alternatives: change the patch parser (same effect, but the MCP pre-check would still refuse).

## R3 The rename warning
- Decision: compare the plan's part names by place with the base song's track names; warn per place where the names
  differ and the new name is absent from the base; only in name mode. Plus `--seed-keys name|position`.
- Rationale: a rename changes notes only in name mode (compiler.cpp:683); the base is the earlier song the person kept.
- Alternatives: store the mode with the song (a stored-format change, out of scope); make position the default (would
  change every committed plan's MIDI, against AC-4).
