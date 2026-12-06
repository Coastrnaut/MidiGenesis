# Quickstart: MG-776

1. Before MG-769: `python -I scripts/experiments/corpus.py holdout verify` -> `"outcome": "sealed"`.
2. Tests: `ctest --preset agent-ninja-release -R "^governance\.r6_holdout_(unsealed|after_freeze)$"` -> 2 pass.
3. After MG-769 (real run): `corpus.py holdout unseal --from {main}/out/r6-holdout --midigenesis <evidence release>/midigenesis.exe`,
   commit tests/fixtures/r6/holdout/, then `holdout verify` -> `verified`; write .autonomy/evidence/MG-776/holdout-unseal.json.
