# Quickstart: validate RP-181

1. `python -I out/rp181/rp181_classify.py --check` reports every scan line with exactly one class and the class counts
   summing to the scan total (1086).
2. For every history or protected decision, the line text equals `git show eac7a8875:<file>` at that line (or the line
   moved only because of an insertion above it in the same file).
3. For every updated or noted decision, the new text names a successor that exists on origin/main (a file, CMake
   script, `mg_repo_check`/`mg_ledger` subcommand or CTest name) or states the retirement.
4. `ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8` passes (report the result).
5. `grep -c -- "- \[ \]" specs/rp-181-stale-script-refs/checklists/*.md` prints 0 for every file.
