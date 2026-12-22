# Data model: MG-2205

Routing dictionary file (`mg.routing`, version 1), canonical JSON:

```json
{"schema":"mg.routing","version":1,"routes":[{"role":"bass","instrument":"Electric Bass (finger)","channel":2,"program":34}]}
```

- `role`: a track role name (`roleName`), unique in the file.
- `instrument`: 1..80 characters, no control characters.
- `channel`: integer 1..16. `program`: integer 1..128.
- Unknown keys are refused. File size at most 256 KiB.
- Made from a song: one entry per role in order of the role's first track; channel and program of that first track;
  instrument = General MIDI name of the program, "Drum kit" for drums and percussion.
