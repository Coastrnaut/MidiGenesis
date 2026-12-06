# Contract: MG-886 tempo warning

`midigenesis_ws studio song create ...` with a brief whose prose holds a tempo-like phrase outside 20..300 BPM and no
structured or usable prose tempo: one warning per phrase in `warnings` (JSON) and as `warning: ...` (stderr):
`tempo phrase '<text>' not used (outside 20..300 BPM); the plan uses <N> BPM`.
