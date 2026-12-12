# Research: Sanitizers and platform matrix (MG-1094)

## R1 - Option and jobs
- Decision: `MIDIGENESIS_SANITIZE` (empty, `address`, `thread`) in `cmake/MidiGenesisCompilerFlags.cmake`; GCC/Clang
  `-fsanitize=address,undefined -fno-omit-frame-pointer` or `-fsanitize=thread`; MSVC `/fsanitize=address`.
  Jobs: linux-gcc ASan+UBSan, linux-clang ASan+UBSan, linux-clang TSan (concurrency test only), windows-msvc ASan
  (manual). Triggers: workflow_dispatch and the candidate commit.
- Rationale: F40 note §3.3; no sanitizer exists today.
- Alternatives: sanitizers on every push (rejected: CI time, F27-AC04 signal policy).

## R2 - Representative set
- `sanitize` label on MG-1092 reliability, MG-1093 path, MGL/SMF fuzz and malformed-input, core generator determinism
  and the workspace concurrency test; committed list checked by `governance.r8_sanitize_set`.

## R3 - Suppressions
- Empty by default; entry `library report_id reason`; product code (`src/`, `include/`) never suppressed.

## R4 - Records and check
- `mg_repo_check candidate-matrix` reads the three records; findings `cell-missing`, `cell-no-log`, `row-commit`,
  `undeclared-skip`, `identity-claim`, `review-missing`, `walkthrough-state`.

## R5 - Planted defect
- Test-only executable under `tests/reliability/planted_asan/` built only when `MIDIGENESIS_SANITIZE=address`; a
  heap use-after-free; its CTest `reliability.planted_asan` is `WILL_FAIL`, so the job fails if ASan misses it.
