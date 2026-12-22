# Data model: MG-3841

- **Scope statement**: a fixed string (several sentences, one paragraph), returned by `gen::promptWordScope()`.
- **Profile view line**: `<preset>\t<basis>\t<metric>=<w.www>[,<metric>=<w.www>...]`; order largest weight first, then
  metric id; one line per catalogued preset in catalogue order; last line `<n> profiles`.
- **Generated block**: lines from the begin marker to the end marker inclusive:
  begin marker, blank, `**Scope of the prompt words.** <statement>`, blank, alias table header and rows
  (`| <phrase> | \`<preset>\` | <origin> |`), blank, `Total: <n> aliases.`, blank, profile table
  (`| Preset | Basis |`, one row per preset), blank, `Profiles: <a> authored, <d> derived, <n> neutral.`, blank, end
  marker.
- **Check result**: exit 0 `alias page current: <file>`; exit 6 `error: [aliases.page_stale] line <k>: page "<old>", generated
  "<new>"`, where k counts from 1 at the begin marker; when the page block is shorter the page text is `(no line)`, when longer the generated text is `(no line)`; exit 6 `[aliases.page_markers] ...`; exit 3 when the file cannot be read.
