# Contract: stored-critique subset builder and manifest (MG-672)

## CLI

`python -I tests/r6/critique/stored/stored_subset.py <command>`

| Command | Effect | Exit |
|---|---|---|
| `write` | regenerate the manifest through the R6-220 loader and write `tests/r6/critique/stored/manifest.json` (LF) | 0 written; 2 refused (loader refusal) |
| `check` | regenerate and compare with the committed manifest (CRLF-normalised), then validate it | 0 `critique stored subset: equal`; 1 differs or invalid (problems printed); 2 refused |

## Library

- `build(corpus) -> dict`: the manifest for a loaded corpus.
- `validate(manifest, corpus) -> list[str]`: problems (empty facts, missing or wrong hash, record not in the loader's
  records, source not in the census, n mismatch, census hash mismatch); empty list = valid.
- `item_object(item, corpus) -> dict`: the pointed finding or change, read from the loader-given path, after checking
  `source_sha256` and `item_sha256` (raises on mismatch). This is how E48 (R6-164) reads item text.

## Manifest

See data-model.md. No reply text, prompt text, request id, idempotency key or credential; no hand labels.

## Test

`governance.r6_critique_stored_corpus`: prints `critique stored corpus: OK` when all checks and planted-failure
self-tests pass.
