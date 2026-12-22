# Contract: claim check (MG-2220)

`cmake -DROOT=<repo> -P tests/governance/claims/no_benefit_claim.cmake`

- Reads every regular file under `<repo>/src` and `<repo>/include`.
- No hit: prints `no_benefit_claim: OK <N> files` and exits 0.
- Hit: prints `no_benefit_claim: FAIL <path>:<line>` for each and exits non-zero (`message(FATAL_ERROR)`).

`cmake -DROOT=<repo> -DPLANT=<tmp> -P tests/governance/claims/no_benefit_claim.cmake`

- Writes `<tmp>/src/planted.cpp` with the old sentence, scans `<tmp>`.
- Rejected as expected: prints `no_benefit_claim: OK planted rejected src/planted.cpp:<line>` and exits 0.
- Not rejected: `message(FATAL_ERROR)`.

CTest: `backlog.cap_0579.ac01` and `backlog.cap_0579.ac01_planted` pass on the script's exit code (no output pattern,
so the test-honesty register needs no entry; implementation note 2026-12-21).
