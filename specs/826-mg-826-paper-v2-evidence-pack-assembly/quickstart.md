# Quickstart: Paper v2 evidence pack assembly

Development (planted root, never of record):

```text
ctest --preset agent-ninja-release -R "^(governance\.r6_release_complete|governance\.r6_release_verify|governance\.r6_release_reuse)$"
```
Expected: three tests, each printing `r6_release_<case>: OK (N checks)`.

Release of record (held until MG-769 and every predecessor, E26 last):

```text
python -I scripts/experiments/evidence.py release assemble --bin-root <main>/out/r6-evidence/<commit>
python -I scripts/experiments/evidence.py release check
```
Expected: `assembled` (findings listed), then `verified`; copy the check report to
`.autonomy/evidence/MG-826/release-selfcheck.json`.
