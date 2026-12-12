# Data model: MG-1116

- **Baseline recount** `tests/r6/paper/citations/baseline-recount.json`: `{ "base": <40-hex>, "perReason": { <reason id>:
  <int> }, "countedLinks": <int>, "provenanceGated": <int>, "sourcesJson": <int>, "sourcesMdLine": <int> }`.
  Rule: the C++ recount on the same content must produce an equal object (key order ignored).
- **Source pin**: `{ path, commit (40 hex), sha256 }`; used when the topic files are not present.
- **Output guard list**: the 10 paths `integrate.py` writes with their sha256 before the run.
