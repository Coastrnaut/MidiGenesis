# Contract: subjects called by the converted tests (all as subprocesses)

| Behaviour | Command | Owner |
|---|---|---|
| census, duplicate and conflict refusal, record listing | `midigenesis_studio_core studio corpus census|read --root R [--sources F] --json` | MG-913 |
| attribute sidecar check (regeneration, pins, holdout prompt hash) | `studio corpus attributes --root R --json` | MG-913 |
| taxonomy and redaction guard | `studio corpus taxonomy --root R --json-out F --md F2 [--check]` | MG-913 |
| holdout verify | `studio corpus holdout-verify --root R --json` | MG-913 |
| holdout unseal | `python -I scripts/experiments/corpus.py holdout unseal --from S --midigenesis EXE` (cwd = planted root) | corpus.py (retained to MG-965) |
| single-reader scan | the MG-913 `governance.r7_corpus_single_reader` program or script with a root argument | MG-913 |
| E13 run | the repository runner on the planted root (dry run, slot binaries), as test_e13.py does today | MG-947, OA |
| E13 analysis on a planted run folder | `mg_evidence entry analyze --entry E13 --run DIR --mode dry --root R` | MG-947 |

Exact argument spellings are taken from the merged MG-913 / MG-947 catalogs at implement time; a difference from this
table is a wording note, not a scope change. Exit codes and outcome strings are the old tests' constants.
