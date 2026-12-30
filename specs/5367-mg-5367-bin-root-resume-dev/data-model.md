# Data model: MG-5367

The files and values are those of MG-5366's data model. Read for this feature:

| File in the run folder | Development mark | Registered mark |
|---|---|---|
| journal.jsonl, a record with a right checksum | `dev` | `registered` |
| summary.json | `dev` | `registered` |
| selfcheck.json | none | `registered` |
| E-NN/result.json, E-NN/manifest.json, E-NN/.mg-run/state.json | `dry` | `registered` |

The first file with a mark, in this order and by entry name, is the one that a message names.

| Marks found | `--bin-root` | `--dev-bin` |
|---|---|---|
| both kinds | refused, mixed | refused, mixed |
| development only | refused | goes on when nothing in the folder is of unknown kind, or the journal says `dev` (MG-5366) |
| registered only | goes on | refused (MG-5366) |
| none | goes on | MG-5366's rule for the unknown kind |
