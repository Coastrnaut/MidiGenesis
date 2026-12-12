# Research: MG-1052

- **R1 Disposable copy**: `git clone --quiet --no-hardlinks --no-checkout <source> <work>/candidate` then
  `checkout --detach <commit>` in the copy. The source repository is only read; a worktree would add metadata to it
  (rejected).
- **R2 Hiding Python**: drop every PATH folder that holds python/python3 (with .exe on Windows) and pass
  `CMAKE_DISABLE_FIND_PACKAGE_Python/Python3/PythonInterp=ON` and `Python_FIND_REGISTRY/Python3_FIND_REGISTRY=NEVER`.
  The driver confirms with `find_program(python python3)` on the filtered PATH (`python_hidden yes`). The Windows `py`
  launcher lives in the system folder, which cannot be dropped; its folder is recorded as `limit`. Alternative: a
  sentinel shim (rejected: find_program does not find .cmd shims on Windows).
- **R3 Steps**: configure (`cmake -S -B` with operator args, generator and make program), build (`cmake --build
  --config`), test (`ctest -C --output-junit`, `-L ^tier_gate$` or `-R <regex>`), each under `cmake -E env PATH=...`.
  JUnit statuses give the counts (run, fail, notrun/disabled).
- **R4 Skipped tests**: counted and listed in the trace and report; they do not change the status (an environment
  skip, such as no local model, is not a docs or Python read). Reversible default; a stricter rule can be added later.
- **R5 Status rules**: trace: blocker if docs were not removed, Python not hidden or a step failed; not_run if a step
  did not run; else technical_pass. Mutation: blocker per missing/uncovered group; not_run if the list is empty.
  Performance: blocker on a lost check; not_run on an unmeasured target, an empty target list or no test listings;
  misses listed only.
- **R6 Summary rows**: a target matches summary rows of side `all` or `candidate` with the same kind and step; with
  several rows (hosts/presets) the largest median counts and every row is listed.
- **R7 Binding**: only when the copied commit is the checkout's HEAD (MG-1051 binds HEAD); otherwise the driver says
  `not bound (commit is not HEAD)`.
