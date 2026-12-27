# Converge: MG-1246 (2026-12-24)

Code read on feat/group-5-midi-export at 92af56082b: first look by the group 5 agent (step 5); the counting converge is
another agent's. Tests from the slot-6 runs C:/GIT/MidiGenesis-tmp/group-logs/g5/t2.log (158/159, the failing
cli.preview_response is not this id's) and t4.log; the plant from plants-results.txt in the same folder. Outcome: gaps listed.

Product path (used by the rows below as "the generate path"): `midigenesis generate --preset P --seed S --strategy
lead=contour_wave --out F.mid`: src/cli/main.cpp:3921 calls cmdGenerate (:728); --strategy is read at :506-525;
src/generators/catalog.cpp:255 registers contour_wave and :266 calls generatePhrase; src/generators/melody.cpp:227 calls
performanceContour, whose Wave case at :52 calls pmath::sin.

| Item | (a) Entry point, file:line | (b) Registered test, assertion | (c) Result |
|---|---|---|---|
| FR-001 sin/cos/tan/log/log2/log10/sqrt in generators and specialists go through pmath | the generate path; other sites e.g. melody.cpp:255 pmath::sqrt, :816 pmath::log2; specialist_stage.cpp, expression_specialist.cpp, math_engines.cpp, spectral_mappings.cpp hold pmath:: calls | governance.portable_math_calls (tests/repo_check/batches/mg-1246.cmake:4, pass text "portable math calls: OK"); Passed, t2.log:56 | met |
| FR-002 pmath::log2 (exact at powers of two) and pmath::sqrt | include/midigenesis/core/portable_math.h:36, :39; src/core/portable_math.cpp:164-170 (frexp, exact exponent), :172; reached through melody.cpp:255, :816 | core.portable_math (tests/core/CMakeLists.txt:14); tests/core_standalone/portable_math_check.cpp:163-164 (every power of two exact), :165 (special values), :170 (4e-16), :174-176 (sqrt equals std::sqrt); Passed, t2.log:247 | met |
| FR-003 check lists each direct call (file, line) and fails; planted case fails | developer command `mg_repo_check portable-math-calls` (tools/repo_check/checks/portable_math_calls.cpp:178); not a product path | governance.portable_math_calls_selftest (mg-1246.cmake:6); portable_math_calls.cpp:147 (std::sin names bad.cpp:2), :151 (bare sqrt), :155 (::log10, std::log2), :143 (comments, sinc, x.log pass); Passed, t2.log:106. Plant planted-MG-1246-direct-sin-call: RED, governance.portable_math_calls failed | met |
| FR-004 X8 contour_wave census, versioned table, in CTest | the generate path, run by the driver tests/cmake/x8_contour_wave_census.cmake:39-40 (real binary, 3 presets x seeds 1-3) | regression.x8_contour_wave_census (tests/regression/CMakeLists.txt:107-110, table contour_wave_v2.tsv); driver :101 MISMATCH, :114 fails, :116 "OK 9 outputs"; Passed, t2.log:140 | met on Windows; Linux and macOS: see SC-002 |
| FR-005 X1 census, goldens and pins unchanged, or versioned | the generate path and `mgl compile` (x1 driver) | regression.x1_census (tests/regression/CMakeLists.txt:95-99, "OK 132 outputs", table hashes_v3.tsv), regression.x1_census_negative (:100-105), core.r7_note_identity (tests/core/CMakeLists.txt:2331); Passed, t2.log:36, :82, :184. contour_wave_v1.tsv:3 says it was written before the change; v2 was written for MG-3844, not this id | met |
| FR-006 core Qt-free and offline | not a path; src/core and src/generators are mg_core | the configure-time guard cmake/MidiGenesisQtFreeGuard.cmake and build.qt_free_core_guard (tests/build.cmake:32-36); neither run is in t2/t4 | gap: no run shown (left to the gate) |
| SC-001 0 direct calls, planted case 1 finding | as FR-001 and FR-003 | as FR-001 and FR-003 | met |
| SC-002 X1 and X8 pass on Windows, Linux and macOS CI | the generate path | the same two tests; linux-ci.yml:198 and the macOS job run the whole Release suite, but no Linux or macOS run of 92af56082b is cited | gap: no Linux or macOS run of this commit |
| SC-003 0 Windows hashes moved | as FR-005 | as FR-005; tasks.md T008 records "no hash moved". t4.log:8-11 re-ran 4 tests named *golden* (region lock, secret scan, parity); they are not generator output pins | met |
| US1/AC1, US1/AC2 | as SC-002 | as SC-002 | gap: as SC-002 |
| US1/AC3 | as SC-003 | as SC-003 | met |
| US2/AC1 the tree reports no direct call | as FR-001 | as FR-001 | met |
| US2/AC2 a planted std::sin is named with file and line | as FR-003 | portable_math_calls.cpp:147 | met |
| Edge: bare `sin(`, `::log(`; `sinc`, `pmath::sin`, comments not calls | as FR-003 | portable_math_calls.cpp:143, :151, :155 | met |
| Edge: exp and pow out of scope | the check now also covers exp and pow (portable_math_calls.cpp:19-20, MG-3786), beyond this spec | portable_math_calls.cpp:157-160 | met (wider than the spec) |
| tasks.md T011 audit rows and `^(governance|docs)\.` run | tests/test-audit.tsv:2515, :2516, :2528 hold the three new tests | the governance and docs run is not in t2/t4 | gap: T011 still open (rows exist, run not shown) |

User-path block (the generate path writes a .mid; nothing is paid and no state is resumed):

```
PATH    command: midigenesis generate --preset synthwave --seed 1 --strategy lead=contour_wave --out F.mid --project F.mgproj
INPUT   a preset, a seed and the contour_wave lead
SEES    exit 0 and "track LEAD strategy=contour_wave notes=N" (driver :45)
STORED  F.mid and F.mgproj, whose SMF sha256 equals the table row
KILL    not applicable: no send, no booking; a killed run is simply run again and writes the same bytes
NOT     a direct std::sin in a generator: governance.portable_math_calls fails (plant RED); a moved hash: MISMATCH (driver :101)
TEST    regression.x8_contour_wave_census (gate tier), runs the real binary; cli.group5_midi_export_e2e does not cover this id
```
