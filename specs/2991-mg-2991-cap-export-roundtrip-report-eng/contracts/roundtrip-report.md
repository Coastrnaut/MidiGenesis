# Contract: roundtrip_report.json and CLI

```json
{"schema":"midigenesis.roundtrip_report","version":1,"intent_kept":true,
 "files":[{"target":"score.musicxml","read_back":{"ok":true,"error":""},"notes":12,"matched":12,
   "diagnostics":[{"kind":"dynamics","part":1,"part_name":"Keys","bar":0,"detail":"..."}],
   "intent":{"kept":true,"checks":[{"name":"onsets","carried":true,"kept":true,"differing":0,"part":0,"bar":0,"detail":""},
     {"name":"loudness_order",...},{"name":"articulations",...}]}},
  {"target":"full_composition.mid", ...}]}
```

Keys sorted as the product's Json writes them. No paths, no times.

CLI: `midigenesis export <song> --roundtrip-report ...` prints
`round-trip: score intent kept|not kept, midi intent kept|not kept`.

Score: a voice-1 `<direction placement="above"><direction-type><words>ord.</words></direction-type></direction>` at the
first non-legato onset after a legato run. Reader: voice-1 notes from a `legato` words direction up to an `ord.` one get the
legato articulation.
