# Contract: factory pick (MG-3664)

```text
midigenesis factory pick RUN [--count N]      # N in 1..200, default 20
```
Prints one line per pick (`NN cell CCCC dir DIR`) and `picked K of M delivered`.

| Code | Exit | When |
|------|------|------|
| factory.pick_count | 5 | N outside 1..200 |
| factory.pick_out_repo | 5 | the run path contains a folder named MidiGenesis-out |
| factory.pick_empty | 5 | no eligible delivered song (nothing written or moved) |
| io.* | 3 | a copy, move or write failed |
| cli.usage | 2 | bad arguments |
