# Data model: MG-513

## MusicalPosition (core)

| Field | Type | Rule |
|---|---|---|
| bar | int | 0-based, ≥ 0 |
| beat | int | 0-based, `< numerator` of the bar's meter |
| tick | Tick | 0-based, `< ticksPerBeat(bar)` |

Display: `formatPosition` gives `"{bar+1}.{beat+1}.{tick}"`. `parsePosition` is the inverse and refuses malformed text (`time.bad_position`).

## Reference fixture `tests/fixtures/tempo_map/reference_v1.json`

```json
{ "schema": "midigenesis.tempo_fixture", "version": 1,
  "cases": [ { "name": "...", "ppq": 480,
               "tempos": [ {"tick": 0, "micros": 500000} ],
               "meters": [ {"bar": 0, "num": 4, "den": 4} ],
               "probes": [ {"tick": 1440, "us_num": 2000000, "us_den": 1, "pos": "1.4.0"} ],
               "inverse": [ {"us": 1999999, "tick": 1439} ] } ] }
```

`us_num/us_den` is the reduced rational of microseconds. `pos` is the 1-based display form. `inverse` probes are microseconds converted to a tick with floor.
