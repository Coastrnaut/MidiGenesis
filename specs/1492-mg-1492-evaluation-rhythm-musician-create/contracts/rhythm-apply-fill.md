# Contract: `rhythm.apply` with `fill_before`

Input: the fields of `rhythm.apply`, with `fill_before` (a section name) in place of `section` or the bars. Output: as
before; `provenance.from_bar` and `provenance.to_bar` are the fill bar, `provenance.transaction` is the exact change.

| Refusal | When |
|---|---|
| `mcp.rhythm.fill_section` | unknown section, or the first one |
| `mcp.generator.region` | `fill_before` together with another region |
| `mcp.generator.section_override` | the bar's section plays another engine by override |
| `mgl.tx.locked_track` | the drum track or its notes are locked |

`edit.undo` with the candidate id restores the opened project's revision.
