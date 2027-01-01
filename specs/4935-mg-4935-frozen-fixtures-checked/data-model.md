# Data model: MG-4935

No new data. Read from `tests/fixtures/r6/manifest.json`:

| Field | Use |
|---|---|
| `files[].path`, `.sha256`, `.bytes` | compared with the file, for paths under `main/` and the target schema |
| `files[]` row of the seal file | only its text, for the hash over the list |
| `set_sha256` | equals the hash over all rows |
| `authorship`, `run_seeds`, `seed_family` | as in the existing check |
