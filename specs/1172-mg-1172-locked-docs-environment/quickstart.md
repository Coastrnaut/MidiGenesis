# Quickstart: Locked docs environment

Prerequisites: the pinned Python minor version; the wheels in `.docs-wheels/` (run `fetch` once, on purpose).

1. `python -I manual/_env/docs.py check-lock` → exit 0, no findings.
2. For each planted lock in `manual/_env/fixtures/lock/`: `python -I manual/_env/docs.py check-lock --lock <file>` →
   exit 1 with the planted rule named (unpinned, unhashed, hash-mismatch, no-licence-row, unreviewed-licence).
3. Turn the network off and make sure no C++ compiler is on the path, then run
   `python -I manual/_env/docs.py build` on a clean checkout → exit 0 and `build/manual/html/index.html` exists.
4. Remove one wheel from `.docs-wheels/` and run `build` → exit 1 naming the missing wheel; nothing is downloaded.
5. `git status` → no tracked file changed (rendered output stays in `build/`).
