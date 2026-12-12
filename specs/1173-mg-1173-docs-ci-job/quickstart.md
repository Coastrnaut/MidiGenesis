# Quickstart: Docs CI job

Prerequisites: MG-1171 and MG-1172 in place; the wheel set fetched (MG-1172 quickstart).

1. Locally: `python -I manual/_env/docs.py build`, then `rules`, `refs`, `inputs`, `independence` → each exit 0.
2. For each planted fixture in `manual/_env/fixtures/ci/`, run its check with `--root <fixture>` → exit 1 naming the
   planted file.
3. Push a branch that changes one manual page → the `docs` job runs and is green; no product job starts.
4. Push a branch whose planted product build file reads `manual/` (on a throwaway branch) → `docs` fails in
   `independence`.
5. Start the workflow by hand → the summary shows measures for the real manual, 2,000 and 10,000 records with verdicts.
6. Search CMake files, presets and `cmake/gate.cmake` for the independence rules → 0 findings (same as step 1).
