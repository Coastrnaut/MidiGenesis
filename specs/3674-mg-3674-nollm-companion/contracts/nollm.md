# Contract: `midigenesis nollm`

## generate

```text
midigenesis nollm generate --seed S --count N --out DIR
```

- S is an unsigned 64-bit number. N is 1..5000.
- DIR must be absent or empty, and must not lie inside MidiGenesis-out.
- The command writes `DIR/manifest.json` and `DIR/F0001.chart` .. `DIR/FNNNN.chart`, all with LF endings.
- Its last stdout line is `generated N charts sha256 <manifest sha256>`.

## run

```text
midigenesis nollm run FIXTURES --outcomes-sha256 H --out DIR
```

- H is 64 lower-case hex characters, research's posted hash of its frozen expected outcomes.
- FIXTURES holds a manifest.json and its charts. Every chart's bytes must match its manifest sha256.
- DIR follows the same rules as for generate.
- The command writes `DIR/run.json`, `DIR/midi/<fixture>.mid` for each chart the product exported, and
  `DIR/edits/<fixture>-e<n>.chart` for each edit the product wrote.
- Its last stdout line is `ran N charts sha256 <run.json sha256>`.

## Refusals

Refusals exit 5 and write nothing:

| Code | When |
|---|---|
| nollm.count | N is outside 1..5000 |
| nollm.out_repo | A path component is MidiGenesis-out |
| nollm.out_not_empty | DIR exists and is not empty |
| nollm.outcomes_hash | H is missing or malformed |
| nollm.manifest | The manifest is missing, not mg.nollm.fixtures/1, or malformed |
| nollm.fixture_digest | A chart is missing or its sha256 differs |

Other exit codes: 2 for usage errors, 3 for I/O errors.

## Edit application (runner)

1. extractChart with {dialect, lane, source, section, boundary_policy "preserve"}.
2. Change the extracted notes as the plan's class says:
   - repitch: note k gets pitch + d, clamped to 0..127;
   - add: append {start, duration, pitch, velocity};
   - remove: drop note k;
   - replace: the notes become the plan's notes;
   - empty: set `empty: true` with notes [].
3. writeChart with the request, `source` set to the chart text.

Every result code or value comes from the product. A note index k maps to `((k-1) mod n)+1`.
