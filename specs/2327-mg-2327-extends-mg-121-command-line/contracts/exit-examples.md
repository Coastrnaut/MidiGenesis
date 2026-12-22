# Contract: documented exit examples (MG-2327)

| Example | Exit | Message |
|---|---|---|
| `midigenesis validate song.wav` | 4 | stderr names `midi.bad_header` |
| `midigenesis batch not-batch.json --dir D` | 4 | `not a midigenesis.batch config` |
| `midigenesis batch batch.json --dir D` (one item fails) | 6 | stdout `batch done=1 failed=1`, stderr `item 'bad' failed:` |

The troubleshooting table rows `| 4 |` and `| 6 |` name these examples.
