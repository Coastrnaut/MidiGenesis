# Contract: `mg_evidence harmonise-compare`

```text
harmonise-compare --song FILE.mid --melody-track N --out DIR [--method ID]... [--seeds K] [--seed S]
```

`N` counts the tracks with notes from 1. `K` is 1 to 64, default 8. `S` is the first seed, default 1.

`DIR` must be missing or empty. It gets `report.json` and one `<family>.mid` per family with a result.

`report.json`, schema `mg.evidence.harmonise/1`: `song_sha256`, `melody_track`, `bars`, `seeds`, `first_seed`, `note` (the methods do not
read the melody; a family with more methods gets more tries; the fit is not a judgement of quality), and `methods`, sorted by family and id. Each has `family`, `id`,
`seeds_tried` and either `seed`, `fit` (0 to 1), `chords` (per bar the names of the notes sounding at its start) and `file` for the one written, or `refused`
with `code` and `message`.

| Exit | Case |
|---|---|
| 0 | at least two families gave a result |
| 2 | bad arguments, unknown method, melody track missing, empty or drums |
| 3 | the song cannot be read, or `DIR` is not empty |
| 7 | `evidence.harmonise.one_family`: fewer than two families; nothing is written |
| 7 | `evidence.harmonise.sealed_name`: a path with a sealed name; the name is not repeated |
