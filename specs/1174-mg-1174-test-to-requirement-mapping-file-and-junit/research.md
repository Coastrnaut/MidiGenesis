# Research: Test-to-requirement mapping file and JUnit adapter

## R1. Explicit map, not labels
- Decision: a tab-separated map file in the manual.
- Rationale: owner answer Q4; CMake labels are semicolon lists and labels may serve test selection, so turning them
  into requirement ids would mix two purposes and change test registration (steer 11.8.3).
- Alternatives: requirement ids as CTest labels or properties exported in JUnit (rejected by Q4).

## R2. Stable test key
- Decision: configuration + CTest test name + assertion id (or `-`).
- Rationale: the same test runs in several configurations and shards; the configuration keeps results apart.

## R3. Getting results
- Decision: one run id in `run.txt`; a separate `fetch-results` step downloads that run's artifacts from this
  repository's own CI.
- Rationale: steer 11.8.3 allows artifact download only from an authorized exact run; the build step stays offline.

## R4. Staleness
- Decision: stale when the run's revision differs from the commit being built; show both and the distance.
- Rationale: simple, honest and never shows an old pass as current.

## R5. Safe reading
- Decision: refuse files over 50 MiB or containing a document type or entity declaration before parsing; parse a
  derived copy.
- Rationale: avoids entity attacks without adding a package to the lock.

## R6. Sphinx-Test-Reports pilot
- Decision: optional pilot judged by RP-228 on the planted fixtures plus one real result set, in a private environment
  from a pinned, hashed pilot lock; the default path uses the adapter's own output.
- Rationale: owner answer Q1; its JUnit property linking needs comma-separated values and its id handling must be
  checked (steer 11.8 tool notes).
