# Amendment 001: requirements gaps found by the make-up checklist (2026-12-13)

Found by `checklists/make-up.md` (CHK004-CHK006, CHK009, CHK011) during the Spec Kit make-up run the lead asked for on
2026-12-13 01:09. They state what the code already does; the gated spec text is left as it was.

- **Free-note velocity (CHK004)**: a free note starting on a strong beat gets velocity 96, any other free note 82 (the
  MG-222 grid values); anchors keep their own velocity.
- **Anchor span (CHK005)**: the edge case "an anchor starting outside the bars" reads "an anchor whose span (start to
  start + length) is not inside the bars", as the contract says: an anchor ending past the last bar is
  `melody.anchor_out_of_range`.
- **Superseded assumption (CHK006)**: anchors are exposed through MCP `melody.constrained` (task T008); the Assumption
  that this is outside the lane is superseded. MGL anchors remain a request (T010).
- **MCP anchors (CHK009)**: `anchors` holds 1..64 items of `start`, `duration`, `pitch` and optional `velocity` (default
  96); an anchor outside the bar span is refused with `mcp.melody.span`; giving `anchors` with `end_pitch_class`,
  `notes_per_beat`, `chord_tones_on_strong_beats` or `beam_width` is refused with `mcp.melody.anchors_conflict` (never
  ignored); the provenance names `max_leap` and the anchor count. Test `TestMcpMelody::constrainedAnchors`.
- **Whole-span anchor (CHK011)**: anchors that cover every tick leave no free cell; the result is the anchors alone, not
  an error.
