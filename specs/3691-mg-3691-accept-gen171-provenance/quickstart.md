# Quickstart: MG-3691

1. Build Release (`agent-ninja-release`) so that midigenesis.exe and mg_evidence.exe exist.
2. Run `ctest --preset agent-ninja-release -R "^(cli\.chart_accept|core\.factory_reprove)$"` through the test token.
   Expected: the planted cases in accept_test.py pass:
   - a pure generator morph gives `gen171` with no attack-count cause;
   - a re-pitch or shortening after it gives `gen171+post-edit` and inconclusive, but not under `--post-edit-policy allow`;
   - no trace, a wrong hash or a non-joining trace gives `refused`.
3. By hand: `python -I scripts/experiments/review/accept.py CONTRACT.json --bin-dir DIR [--post-edit-policy allow]`
   prints the verdict with its `gen171` section.
