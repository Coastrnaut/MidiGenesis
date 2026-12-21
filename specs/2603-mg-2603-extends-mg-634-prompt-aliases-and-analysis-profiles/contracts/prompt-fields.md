# Contract: generate --prompt field lines (MG-2603)

Order before `wrote`: key line, tempo line, [tempo-word notice], metre line, length line, preset line.

- `prompt tempo: <n> BPM (tempo word "<w>": the low end|the high end|the default of preset <id>, <min>-<max> BPM)[; also read and not used: "<w2>" ...]`
- `notice: tempo word "<w>" not used: the stated tempo wins`
- `prompt meter: <n/d> (stated "<text>")` | `notice: meter not stated; using <n/d>` | `prompt meter: ... overridden by --meter <v>`
- `prompt length: <s> seconds (stated "<text>"); made <bars> bars, <made> seconds` |
  `notice: length not stated; using the form of preset <id> (<bars> bars, <made> seconds)` |
  `prompt length: ... overridden by --duration <v>|--bars <v>`
- Keys: "in e-flat", "in f-sharp", "in f#", "key of a-flat" are major keys; "in eb", "in a flat field", "in g" are not.
