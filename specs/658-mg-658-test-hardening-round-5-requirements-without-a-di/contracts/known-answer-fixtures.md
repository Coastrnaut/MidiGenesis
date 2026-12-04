# Contract: known-answer fixtures (MG-658)

UTF-8 JSON, one object: `{"schema":"mg.r6.known_answers/1","family":"<theme_recurrence|expressive|groove>","cases":[...]}`.

Case:

```json
{"name":"...", "derivation":"...",
 "ppq":480, "tempos":[[0,120.0]], "meters":[[0,4,4]],
 "sections":[{"label":"A","startBar":0,"bars":1}],
 "motifs":["M1"],
 "tracks":[{"name":"lead","role":"lead","channel":0,
            "notes":[[start,duration,pitch,velocity,"motifId or empty"]]}],
 "expect":{"<metric id>":{"raw":0.25,"explanation":"theme M1"} | {"unknown":"reason substring"}}}
```

- Omitted `ppq`, `tempos`, `meters`, `sections`, `motifs`: 480, 120 BPM at 0, 4/4 at bar 0, none, none.
- Roles: drums, bass, piano, lead, pad, strings, percussion, other. Channel 0..15 (9 = percussion).
- A loader error (unknown role, malformed note) fails the test with the case name.
- For `theme_recurrence` the compared value is the baseline metric value (a share 0..1); for the families it is the
  descriptor's raw value. Tolerance 1e-9.
- `derive_known_answers.py --check <file>` recomputes every expected value of the expressive and groove files from the
  documented formulas and fails on any difference; `--write` rewrites them (only after an intended formula change).
