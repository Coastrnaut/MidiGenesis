# Contract: the place of a validation message

| Route | Where the object stands |
|---|---|
| `mgl validate PLAN --json`, also with `--brief` | each entry of `diagnostics` |
| `mgl validate PLAN --lint --json`, also with `--brief` | each entry of `validation` and of the lint findings |
| `mgl validate PLAN`, `--lint`, `--brief` as text | in brackets after the message |
| MCP `mgl.validate`, `mgl.format` | each entry of `diagnostics` |
| MCP `mgl.lint` | each entry of `findings` |

The fields of today stay. The published schemas of the three tools name the object as optional. New object:

```json
"place": {"lane": "LEAD", "section": "B", "section_bar": 1, "song_bar": 5, "tick": 7680, "places": 1, "scope": "construct"}
"place": {"scope": "song", "bar_reason": "whole_song"}
"place": {"scope": "song", "bar_reason": "whole_song", "line_reason": "json_plan"}
"place": {"scope": "song", "bar_reason": "list_cut", "line_reason": "list_cut"}
"place": {"lane": "LEAD", "section": "B", "section_bar": 3, "song_bar": 7, "tick": 11520, "places": 1, "scope": "construct",
          "names": {"kind": "theme", "name": "main", "own_bar": 3}}
```

- `lane` is the track; it is missing when the warning isn't about one track. `section` and `section_bar` come with `song_bar`.
- `song_bar` and `tick` are both there or both missing. If they are missing, `bar_reason` is there.
- `line_reason` is there exactly when there is no line: for JSON plans (`json_plan`) and for the closing line of a cut list (`list_cut`, both forms).
- A message that names a bar of the song has that bar in `place`. One that counts the bars of a theme or harmony has the song bar there and `names`.
- Printed form: the line of today (file and line, code, message, hint if any), then the place in brackets, at the very end:

```text
w.mgl: 9:7 "LEAD": warning CODE: MESSAGE (bar 5, tick 7680)
w.json: /tracks/0/params/density_mode: warning CODE: MESSAGE (bar 5, tick 7680; no MGL line: the plan is JSON)
```

- Exit codes and order do not change.
