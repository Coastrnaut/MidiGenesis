# Data model: MG-1303

- **Setup summary**: `workFolder`, `program`, `cliVersion`, `args` (with `<rules>` and `<model>` as placeholders), `text` (one item per line), `sha256` of `text`. `text` and `sha256` are empty without a program.
- **Route settings `setup_confirmed`** (optional object): `{"sha256": "<64 hex>", "at": "<ISO UTC>"}`; absent with `chosen: true` = an older choice, which stays on.
- **Settings log**: `<time> setup summary <sha256> confirmed by the person`, then the line of today for the choice.
