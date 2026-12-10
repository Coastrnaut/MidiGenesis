# Research: MG-1026

## R1. Where the helpers live
- **Decision**: header-only `core/hash.h`; SHA-256 stays in project.cpp.
- **Rationale**: no new src file (S6), usable by every mg_core user and by repo_check (links mg_core). mg_ledger keeps
  its copy (S2) until it can link a shared helper.
- **Alternatives**: mg_platform (would move the SHA-256 code and touch S6).

## R2. Error code of sha256File
- **Decision**: keep `io.read` for every failure (spec FR-002 corrected during plan).
- **Rationale**: 27 callers outside the ledger; the code string reaches reports. Adding `io.not_found` would change
  outputs. The defect is the POSIX folder case producing an empty digest; a regular-file check closes it.

## R3. LF rule
- **Decision**: `sha256HexLf` = `sha256Hex(lf(text))` with lf identical to src/analysis/py_json.cpp:232 (drop CR
  before LF). The rule is re-implemented in hash.h (a few lines) so core does not depend on analysis; corpus.cpp's
  value check (existing corpus tests) proves equality.

## R4. CRC-32
- **Decision**: constexpr 256-entry table, `crc32Update(crc, data, size)` with crc starting at 0 (same contract as
  archive_container.h:18), `crc32(bytes)`. Bitwise copy in shot_util gives identical values (same polynomial).

## R5. FNV-1a callers
| Caller | Form | Basis | Disposition |
|---|---|---|---|
| src/core/random.cpp:11 | bytes | project | forward |
| src/pianoroll/proposal.cpp:16 | bytes (u64 little-endian, strings) | project | `fnv1a64Update` |
| src/orchestration/pairwise_judge.cpp:39 | bytes, seeded basis | caller value | `fnv1a64(s, basis)` |
| src/mcp/studio/studio_toolsafety_fuzz.cpp:55 | bytes | project | forward |
| include/midigenesis/workspace/ids.h:152 | 16 bytes | project | `fnv1a64Update` |
| src/mgl/motif.cpp:38 | bytes | standard | `fnv1a64(s, kStdFnvBasis)` |
| src/analysis/analysis.cpp:596 | whole 64-bit values | project | kept (not byte FNV) |
| src/pianoroll/render_cache.cpp:21 | whole values | project | kept |

## R6. Guard design
- **Decision**: a CMake script scanning text: CMakeLists.txt and *.cmake under src/ and tools/ for `tests/oracles/`;
  *.h/*.hpp/*.cpp under src/, include/, tools/ for `#include` lines containing `oracles/`. Allow list: one line per
  `<file> <oracle path> <reason>`. Self-test: run the same scan over the planted folder (treated as a root with its own
  src/tools layout) and require both reports.
- **Rationale**: mirrors governance.r7_test_oracle_allowlist (planted self-tests, OK line only when clean and every
  planting reported); static text scan has no build dependency.
- **Alternatives**: extend cmake/OracleIndependence.cmake (it checks the opposite direction and reads a build-generated
  list; mixing would complicate both).

## R7. Large-file golden
- **Decision**: 300 MiB of zero bytes; golden digest computed once by the independent oracle
  (tests/oracles/fileformat/sha256.cpp via its existing test runner) at implement time and committed as a literal in
  the test with a comment naming how it was computed.
