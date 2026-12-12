# Data model: MG-1083c2

- **Pair result**: old tree and new tree (relative path -> bytes, after the declared normalizations), old and new exit
  code, stdout and stderr.
- **Normalizations**: attempts.jsonl setup/song.read hash fields -> "volatile"; manifest.json run_environment block
  dropped; runner-run.json `command` and its manifest.json sha256 -> "declared" (rendering evidence-dir cases only).
- **Assertion id**: RE-nnn (run entry), RR-nnn (rendering), RC-nnn (runner context); one per old check site.
- **Mutant**: name, file (export scripts/experiments/run_experiment.py), from-literal, to-literal, expected failing tests.
