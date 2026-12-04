# Research: RP-172 Python check profile

## R1. How to profile a check without changing it

- **Decision**: run the check script in process under `cProfile` via `runpy.run_path`, with `sys.addaudithook` counting `open`, `subprocess.Popen`, `os.scandir`/`os.listdir` and `glob.glob` events.
- **Rationale**: no change to scripts/; audit events are emitted by the stdlib itself, so counts are exact for the traced process.
- **Alternatives**: `python -m cProfile` alone (no launch/open counts); Process Monitor (not scriptable, heavier); wrapping via sitecustomize (blocked by `-I`).

## R2. Unittest modules behind mg_unittest_parallel.py

- **Decision**: the plain run uses the wrapper exactly as CTest does; the traced run loads the module and runs all cases serially in one process so every checker launch is visible.
- **Rationale**: the wrapper's 4 workers hide child work from a parent profile.
- **Alternatives**: profiling each worker (4 profiles to merge, still no grandchild detail).

## R3. The cmake -P hygiene check

- **Decision**: a probe script reproduces the file sets the cmake script iterates (`git ls-files` for the secret scan; the GLOB_RECURSE patterns before the post-glob exclusion filter) and counts files and bytes, in this worktree and read-only in the shared checkout tree.
- **Rationale**: cmake has no profiler for `-P`; the cost is the size of the visited sets.

## R4. Timing environment

- **Decision**: below-normal priority (`BELOW_NORMAL_PRIORITY_CLASS`, inherited), at most 2 checks at once, plain and traced runs mixed in one pool; times labelled as contended.
- **Rationale**: the brief and the shared machine; RP-166 already showed 1.5x swings from contention.

## R5. CI log reading

- **Decision**: `gh run list --workflow windows-ci --status failure --limit 40 --json databaseId,createdAt,headSha`, then `gh run view <id> --log-failed`, saved to out/eng-support/rp172/ci/.
- **Rationale**: read-only; matches RP-166 method.
