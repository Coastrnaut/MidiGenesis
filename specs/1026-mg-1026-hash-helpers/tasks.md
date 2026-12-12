# Tasks: One set of hash helpers and an oracle-contamination guard (MG-1026)

**Input**: Design documents from `specs/1026-mg-1026-hash-helpers/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/hash-helpers.md, quickstart.md

**Tests**: requested (SC-001..SC-004, FR-011): vectors and plantings first; moves after.

**Start rule**: implement after the lead reports MG-1006 done and MG-1023 is implemented on the branch; the append to
tests/governance/CMakeLists.txt waits for MG-1004 and MG-1021 (S11) or the lead's go. Builds/tests only through the
token wrappers (`-DMODE=try`, -j 8, below-normal, ctest -j 4 --timeout 900).

## Phase 1: Setup

- [X] T001 Record the base SHA; create `tests/core/util/hash_check.cpp` with case dispatcher (`vectors`, `large`, `errors`, `crc_fnv`) printing `hash_check: OK`
- [X] T002 Append to `tests/core/CMakeLists.txt`: `mg_test_program(mg_core_tests util_hash_check util/hash_check.cpp)`; tests `core.util_hash_vectors`, `core.util_hash_large_file` (`RUN_SERIAL`, work folder `${CMAKE_CURRENT_BINARY_DIR}/util_hash`), `core.util_hash_errors`, `core.util_crc_fnv`

## Phase 2: Foundational

- [X] T003 Create header-only `include/midigenesis/core/hash.h`: `kMgFnvBasis = 1469598103934665603ull`, `kStdFnvBasis = 14695981039346656037ull`, `kFnvPrime = 1099511628211ull`, constexpr `fnv1a64Update(h, bytes)`, `fnv1a64(bytes, basis)`; constexpr CRC table (reflected 0xEDB88320), `crc32Update(crc, data, size)` "crc starts at 0" and returns the final value for all bytes so far, `crc32(bytes)`; `sha256HexLf(text)` dropping each CR directly before LF (lone CR kept), including `midigenesis/core/project.h` for `sha256Hex`. `mg::crc32Update` coexists with `mg::ws::crc32Update` (include/midigenesis/workspace/archive_container.h:18, namespace mg::ws); the ws one forwards with an explicit `mg::` qualifier

## Phase 3: User Story 1 - Published SHA-256 and read failures (P1)

**Independent test**: `core.util_hash_vectors`, `core.util_hash_large_file`, `core.util_hash_errors`.

- [X] T004 [US1] Write `vectors`: "" , "abc", the 448-bit message, the 896-bit message, one million "a" with hand-typed FIPS 180-4 digests; each hashed in memory and through `sha256File` over a temp file (the streamed path; block boundaries are crossed by the large-file case); `sha256HexLf("a\r\nb\rc")` equals `sha256Hex("a\nb\rc")`
- [X] T005 [US1] Compute the 300 MiB zero-byte golden once with the independent oracle (tests/oracles/fileformat/sha256 through its existing runner or a one-off build of it), record command and value in a comment, and write `large`: create the file (sparse where possible), `sha256File` equals golden and size 314572800, remove the file in every path
- [X] T006 [US1] Write `errors`: missing path, a folder, and (POSIX) a file with no read permission -> `io.read`, no digest
- [X] T007 [US1] Add the regular-file check to `sha256File` in `src/core/project.cpp` (folder/non-regular -> `io.read` "not a regular file"; open failure message unchanged)
- [X] T008 [US1] Switch `sha256LfOf` in `src/analysis/corpus.cpp:99` to `sha256HexLf`; run the corpus tests (`-R corpus`)

## Phase 4: User Story 2 - Repository checker uses the product hash (P1)

**Independent test**: repo_check tests unchanged; build no longer compiles the oracle SHA-256.

- [X] T009 [US2] Replace the private SHA-256 in `tools/repo_check/checks/shot_util.cpp:31` and `tools/repo_check/checks/ux_inventory.cpp:53` with forwards to `mg::sha256Hex`
- [X] T010 [US2] Replace oracle use in `tools/repo_check/checks/release_util.h:25,298` and `tools/repo_check/checks/r6_283_util.h:22,248` with `mg::sha256Hex` (holdout_seal.h follows through `rel::`), removing the oracle includes
- [X] T011 [US2] Remove `tests/oracles/fileformat/sha256.cpp` from `tools/repo_check/CMakeLists.txt:46` (keep smf.cpp with its MG-862 comment); re-run `cmake --preset` for the slot
- [X] T012 [US2] Run the repo_check, release, holdout-seal and ux tests touched (`-R "repo_check|release|holdout|ux_|shot"`) and compare with the pre-change results

## Phase 5: User Story 3 - Contamination guard (P1)

**Independent test**: `governance.r8_oracle_contamination`.

- [X] T013 [US3] Create plantings under `tests/governance/r8/planted/oracle_contamination/`: `tools/x/CMakeLists.txt` naming `tests/oracles/fileformat/sha256.cpp`, and `src/bad.cpp` with `#include "../../tests/oracles/fileformat/sha256.h"`
- [X] T014 [US3] Create `tests/governance/r8/oracle_contamination_allow.txt` with `tools/repo_check/CMakeLists.txt tests/oracles/fileformat/smf.cpp MG-862 independent DAW-report MIDI reader`
- [X] T015 [US3] Create `tests/governance/r8/oracle_contamination.cmake` (cmake -P, `-DROOT`): scan CMakeLists.txt/*.cmake under src/ and tools/ for `tests/oracles/` (kind `build`) and *.h/*.hpp/*.cpp under src/, include/, tools/ for `#include` lines containing `oracles/` (kind `include`); apply the allow list; report `oracle contamination: <file>: <kind> <oracle path>`; rerun over the planted root and require both reports; print `r8_oracle_contamination: OK files=<n> exceptions=<k>` only when the real scan is clean and both plantings are reported
- [X] T016 [US3] Append `governance.r8_oracle_contamination` to `tests/governance/CMakeLists.txt` (S11, after MG-1004 and MG-1021) with PASS_REGULAR_EXPRESSION on the OK line

## Phase 6: User Story 4 - One CRC-32 and named FNV bases (P2)

**Independent test**: `core.util_crc_fnv` and the moved callers' existing tests.

- [X] T017 [US4] Write `crc_fnv`: CRC-32("123456789") = 0xcbf43926 in one piece and in 2 chunks; FNV-1a standard "" = 0xcbf29ce484222325, "a" = 0xaf63dc4c8601ec8c; `fnv1a64("abc")` (project basis) equals the value recorded from today's `mg::fnv1a64("abc")` before the change
- [X] T018 [P] [US4] `src/core/random.cpp:11` forward; `src/mcp/studio/studio_toolsafety_fuzz.cpp:55` forward; `src/orchestration/pairwise_judge.cpp:39` `fnv1a(s, h)` -> `fnv1a64(s, h)`
- [X] T019 [P] [US4] `src/pianoroll/proposal.cpp:16` Fnv::byte -> `fnv1a64Update`; `include/midigenesis/workspace/ids.h:152` -> `fnv1a64Update(kMgFnvBasis, ...)`; `src/mgl/motif.cpp:38` -> `kStdFnvBasis`
- [X] T020 [US4] `src/workspace/archive_container.cpp:75` `crc32Update` forwards to the core one (header declaration kept); `tools/repo_check/checks/shot_util.cpp:75` `crc32` forwards
- [X] T021 [US4] Run the callers' tests (`-R "pianoroll|pairwise|motif|workspace|archive|toolsafety|shot"`) unchanged

## Phase 7: Polish

- [X] T022 Build Release through the build token; targeted tests through the test token: `^core\.util_(hash|crc)`, `^governance\.r8_oracle_contamination$`, the area tests of T008/T012/T021, `^(governance|docs)\.` (only the four known failures)
- [X] T023 Confirm `tools/ledger/`, `tools/evidence/`, `tests/oracles/`, `src/analysis/analysis.cpp`, `src/pianoroll/render_cache.cpp` and `src/CMakeLists.txt` unchanged; plan lists every copy with its disposition (SC-005)

## Dependencies & Execution Order

- T001-T003 first. US1 before US2 (US2 relies on the same product SHA-256). US3 independent (only after US2 removes the
  sha256.cpp line, otherwise the real scan reports it). US4 independent of US1-US3 after T003.
- Tests before the moves in each story.

## Parallel Opportunities

- T018 and T019 (disjoint files). US4 alongside US1/US2.

## Implementation Strategy

MVP = US1 + US2 (AC03). Then US3 (AC06) and US4. WIP commit per phase.

## Implement notes

- `/speckit-implement` was invoked through the Skill tool before any MG-1026 code was written (base 61522666d plus the
  MG-1024 commits; head before implement dc47f36db).
- T005 deviation (reversible): `mg_oracle_bundle` has no SHA-256 command and a one-off oracle build would need its own
  token-held build, so the 300 MiB zero-byte golden was computed with CPython `hashlib` (an independent implementation;
  command in the test comment): `17a88af83717f68b8bd97873ffcf022c8aed703416fe9b08e0fa9e3287692bf0`. The FIPS 180-4
  vectors still check the product hash against published values.
- T010 scope: eight checker sources used the oracle SHA-256 (the plan named two). All eight now call `mg::sha256Hex`:
  claims_docs.cpp, daw_reports.cpp, protocol.cpp, r6_283_util.h, r6_284_util.h, release_readiness.cpp, release_util.h,
  studio_cli.cpp. Without this the oracle source could not leave the checker build (T011).
- T014: the one exception (the MG-862 independent MIDI reader) needs two allow entries: the build line in
  tools/repo_check/CMakeLists.txt (smf.cpp) and the include in tools/repo_check/checks/daw_reports.cpp (smf.h). The
  real scan prints `exceptions=2` and lists both with the reason.
- T018/T019: each local copy keeps its name and its body forwards to the shared helper (smallest diff, values
  unchanged); pairwise_judge's `fnv1a(s, h)` forwards to `fnv1a64Update(h, s)` instead of being renamed.
- T016 is left open: waits for MG-1004/MG-1021 or the lead's go (S11 order on tests/governance/CMakeLists.txt). The
  script already runs standalone: `cmake -DROOT=<repo> -P tests/governance/r8/oracle_contamination.cmake` printed
  `r8_oracle_contamination: OK files=1780 exceptions=2` on 874f40761.
- T008/T011/T012/T021/T022 wait for the rebuild and the test token (T011's slot re-configure runs with the rebuild).
- T008/T011/T012/T021/T022 results (2026-12-09 ~22:15 EST; slot re-configured, Release build of 1bed3821e through the
  build token, then the test token, `ctest -j 4 --timeout 900`, regex `^core\.util_|corpus|repo_check|release|holdout|
  ux_|shot|pianoroll|pairwise|motif|workspace|archive|toolsafety|^(governance|docs)\.`): 517 of 522 passed.
  core.util_hash_vectors, util_hash_large_file, util_hash_errors, util_crc_fnv, core.r7_corpus, cli.r7_corpus and every
  repo_check/release/holdout/ux/pianoroll/workspace/archive/toolsafety test passed; governance.r6_pin_manifest and
  cmake_script_policy pass after 491c7ba9d and 1bed3821e. Failures: the four known round8/integ ones and
  governance.r6_evidence_build_record (build inputs changed after the MG-769 freeze; every Round 8 branch with build
  input trips it). governance.r8_oracle_contamination is not registered yet (T016); its standalone run is OK.

## Phase 8: Convergence

- [X] T024 Compute the 300 MiB zero-byte golden once with a one-off build of the independent oracle SHA-256 (`tests/oracles/fileformat/sha256.cpp`, built outside every product target through the build token), confirm it equals the value committed in `tests/core/util/hash_check.cpp`, and record the command in the test comment per FR-011 (partial)
- [X] T025 List the six additional oracle SHA-256 users moved to the product hash (claims_docs.cpp, daw_reports.cpp, protocol.cpp, r6_284_util.h, release_readiness.cpp, studio_cli.cpp) with disposition "moved" in `specs/1026-mg-1026-hash-helpers/plan.md` per SC-005 (partial)
- T024 result: the one-off oracle build (cl, through the build token, in the tmp folder) printed 17a88af83717f68b8bd97873ffcf022c8aed703416fe9b08e0fa9e3287692bf0, equal to the committed golden; comment added (comment-only test change). T025: plan.md lists the six extra moved oracle users.
- T016 result (2026-12-12): MG-1004 and MG-1021 are on main and the lead gave the go. The test is registered at the end of
  tests/governance/CMakeLists.txt with a dispositions row, an audit row and an honesty reason; the script now lives in
  tests/governance/repo_structure/ (moved by MG-1188). Its standalone run on db4cb7b6b prints
  `r8_oracle_contamination: OK files=1979 exceptions=2`. The CTest run is proven by the lead's next build or gate.
