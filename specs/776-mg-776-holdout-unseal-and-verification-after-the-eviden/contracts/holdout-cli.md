# Contract: `corpus.py holdout` (MG-776)

```text
python -I scripts/experiments/corpus.py holdout unseal --from DIR [--root DIR] [--midigenesis EXE]
python -I scripts/experiments/corpus.py holdout verify [--root DIR]
```

stdout: one JSON object `{schema: midigenesis.r6.holdout_check.v1, outcome, files, set_sha256, problems[], ...}`.

| Exit | When |
|---|---|
| 0 | done; `outcome` in unsealed, sealed, verified, holdout_hash_mismatch, holdout_files_missing, holdout_files_unexpected, unseal_not_after_freeze, unseal_not_committed |
| 2 | usage (no `--from` for unseal, unknown option) |
| 3 | io (source folder or hash file unreadable) |
| 5 | validation (sealed.sha256 malformed, unseal.json malformed) |
| 7 | refused (no evidence-build record; target already holds files) |
