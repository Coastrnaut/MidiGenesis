# Quickstart: MG-664

```bash
python -I scripts/r6/corpus/loader.py census --check docs/lab/engineering/rounds/round6/results/corpus-census.json
python -I scripts/r6/corpus/loader.py attributes --check
python -I scripts/r6/corpus/loader.py records --kind cell | head -1
cmake --preset windows-msvc
ctest --preset windows-msvc-release -R "^(governance\.r6_corpus_loader|governance\.r6_corpus_census)"
```

Expected: both checks exit 0; the census shows accepted plans 54/55/46/28 (183), no hash mismatches, no holdout prompt
used by MG-286, `holdout_hash_ok: true`; both tests pass. See [contracts/loader-cli.md](contracts/loader-cli.md) and
[data-model.md](data-model.md).
