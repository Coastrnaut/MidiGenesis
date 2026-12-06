# Contract: keyword theme names in the canonical text (MG-880)

- Position: `TRACK <name> { ... IN <SECTION> { THEME <name> } }` and the track-level `THEME <name>`.
- Accepted names: any MGL name (1..64 ASCII letters, digits, `_`), including every word of the lexer keyword list.
- Canonical text: the name is printed bare (`THEME BEAT`). No quoting form exists or is added; MGL stays version 1.
- Round-trip: `parseText(formatText(d))` equals `d` (P2); `formatText` of the result equals the first text (P1); the
  JSON form formats to the same text (P4).
- Unchanged refusals: override `ENGINE`, `PARAM` names and the `FOLLOW HARMONY` target accept only identifiers; a
  keyword there is refused with `mgl.fmt.unrepresentable` (error, path to the field).
