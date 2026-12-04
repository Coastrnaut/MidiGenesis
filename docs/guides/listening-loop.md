# Owner preference loop: blind A/B listening sheets (MG-632)

The symbolic metrics are measurements, not musical judgements: in the research lead's listening set of 2026-12-02
they agreed with the owner in only 1 of 3 decisive pairs (docs/lab/engineering-plan.md, EP-11). This loop lets the
owner's own ears rank variants. It runs offline and never contacts a model.

## 1. Build a package

```text
midigenesis listen package --variants VARIANTS.json --out out/listen/song1 --key out/listen-keys/song1.json [--repeats 2] [--seed 20261203]
```

`VARIANTS.json` lists 2 to 32 variants, each with an id and a rendered clip (for example made with
`midigenesis render`); relative clip paths are resolved against the file's folder. An optional `pairs` list limits
the comparisons (the default is every pair; at most 200 trials including repeats).

- The listening folder receives only the trial clips (`trial001_A.wav`, `trial001_B.wav`, ...) and a blank
  `sheet.csv`. No variant name, engine or id appears in it.
- The answer key goes to `--key`, which must be outside the listening folder (the command refuses a path inside it,
  whatever its letter case). Keep the key away from the listener.
- Sides are balanced: every variant is on side A and side B equally often (difference at most 1). The order is
  shuffled from the seed, never plays the same pair twice in a row, and repeats some pairs later with the sides
  swapped (at least 2 trials later).
- Clips and keys belong in the gitignored `out/` folder; never commit rendered audio.

## 2. Listen and fill the sheet

Open `sheet.csv` in any text editor or spreadsheet. For each trial write `A`, `B` or `=` (no preference). A
spreadsheet may read a lone `=` as a formula, so `same` is accepted too. Leave a trial blank to skip it. Set the
provenance cell to `owner-run` when you filled the sheet yourself. `synthetic-test` is only for generated test
fixtures.

## 3. Rank

```text
midigenesis listen rank --key out/listen-keys/song1.json --sheet out/listen/song1/sheet.csv --text
```

The output shows, for each variant, its Bradley-Terry weight (the shares sum to 1 over the compared variants), its
chance of being preferred over an average variant (the same scale the MG-506 ranking uses for "your choices"), its
strength and how many comparisons it has. It also shows:

- **consistency**: of the repeated pairs you rated both times, the share where you chose the same variant both
  times (or `=` both times). It reads `unknown` until a repeated pair is rated twice. A low rate means the
  differences are small or position-driven. With one listener and a few repeats it is a rough signal, not a
  reliability coefficient.
- **side_a_share**: the share of decisive choices that named side A. A value far from 0.5 suggests a position
  habit.
- The data label and sufficiency of the fit (MG-283). A small sheet is reported as insufficient and is never
  hidden. Variants you never compared are listed last with unknown weights, never zero.

Ranking reads the key and the sheet and writes nothing. Without `--text` the output is one JSON object
(`mg.listening.rank/1`).

## 4. Into the song (optional)

When the variants are stored candidates of one task (their ids are the candidate record hashes), the core API
`orch::importListeningSheet` records each rated trial of an `owner-run` sheet as your pairwise choice (MG-504,
reason `blind listening <package> trial <n>`). The variant ranking (MG-506) with "your choices" weighted then
follows your ears. Only the person can import. Synthetic sheets are refused. A second import adds nothing, and an
MG-504 reset retires the imported choices like any others. The music, locks and revisions are never changed.

## Rules

- Synthetic-test ratings are labelled synthetic in every output (`owner_listening=no`) and are never counted as
  owner listening. The fixtures in `tests/fixtures/listening_loop/` are synthetic; nobody listened to them.
- Your choices stay on this machine. Nothing is uploaded.
- Sources: Bradley and Terry 1952 (register S039) and Hunter 2004 (S1122) for the model; ITU-R BS.1534 (S037) for
  blind randomized presentation; see the MG-632 row of docs/lab/engineering/rounds/round5/research/song-craft-register.md.
