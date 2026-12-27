# Contract: cause on lint.engine.precondition (MG-1976)

- Only when engine cells are asked for (CLI `mgl validate --lint`, MCP `mgl.lint`).
- JSON finding gains `"cause": "section_length" | "chords" | "other"`; no other key changes; lint JSON version unchanged.
- Text: section_length "section '<s>' is <b> bar(s); engine <e> needs at least <n> bars in a song"; chords "engine <e>
  refuses the chords of section '<s>' ([code])"; other unchanged.
- Test: `mgl.lint_engine_limits_in_context`.
