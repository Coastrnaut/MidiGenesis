# Quickstart: Test-to-requirement mapping file and JUnit adapter

Prerequisites: MG-1171, MG-1172 and MG-1173 in place.

1. For each fixture in `manual/_env/fixtures/trace/`: `python -I manual/_env/docs.py trace --results <fixture>
   --map <fixture>/test-map.tsv` → the planted finding or status (unknown-key, unmapped-test notice, unknown-id, duplicate-line,
   unavailable, stale, mismatch).
2. Record the digests of a results folder, run `trace` on it, and compare the digests → equal.
3. Put a real run id in `manual/trace/run.txt`; push → the docs job's `fetch-results` then `trace` steps run; the
   manual shows statuses, with stale results showing both revisions.
4. `git diff` of the feature → no CMake, CTest registration, label, property or test source changed.
