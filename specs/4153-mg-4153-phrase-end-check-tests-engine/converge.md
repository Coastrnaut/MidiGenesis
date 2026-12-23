# Convergence: MG-4153 (by reading; not built or run yet, T009 waits for the shared build)

Written by hand: each requirement with the code that meets it and the assertion that reads it, in
tests/core_standalone/phrase_end_engine_check.cpp.

| Item | Code | Assertion |
|---|---|---|
| FR-001 engine run directly on the compiler's input | recordedInputs :76 (wrapper `mg4153_<engine>` under the engine's own info records each input); readDirect :115 runs the engine through the registry | direct :135 (2 sections handed over, 4 ends told) |
| FR-002 verdict per engine, seed, section, end | notClosed :98 (latest note in the cadence chord, target pitch class from the handed-over list, sounds to the end); misses printed with engine, seed, section, end tick | direct :144 |
| FR-003 ignoring engine reported | ignoring :179 (steady D E F G notes, told the ends) | :191 closed == 0 of 4 |
| FR-004 rule switched off caught | planted :150 (recorded inputs with the ends removed) | :159 missed >= 1 of 20 per engine |
| FR-005 compiled case kept | ignoring: compiled notes read as MG-2714 reads them (latest note of the phrase's last bar a C held to the end) | :201 compiledClosed == 4 |
| FR-006 no product change; MG-2714 unchanged | only tests/core_standalone/phrase_end_engine_check.cpp and tests/generators/CMakeLists.txt (new entries after backlog.r8_441) | diff review |
| SC-001 8 x 5 x 4 | direct | :144 |
| SC-002 8 of 8 miss one of 20 | planted | :159 |
| SC-003 1 of 1 reported, compiled closes | ignoring | :191, :201 |
| SC-004 0 product files | diff | review |
| Ledger AC-1 [planted: rule switched off] | direct + planted | :144, :159 |
| Ledger AC-2 | ignoring | :191 |
| Analysis U1 (target list) | notClosed reads the targets the compiler hands over (cadenceTargets: the tonic for authentic) | :98 |
| Analysis U2 (compiled reading) | restated in ignoring, not linked | :196-201 |

Lead ruling 2026-12-22 (research read, round 2): added rows.

| Item | Code | Assertion |
|---|---|---|
| Which engines (spec ruling) | kEngines (8) | all cases loop over the 8 |
| Target rule, not program output | Harmony targets (kAuthentic {C}, kHalf {G, D}, kHalfBar {C}); notClosed uses them | readDirect: handed-over targets equal the rule's set |
| FR-007, SC-004 half cadence | half() | closesAll(kHalf); planted tonic engine 0 of 4 closed per seed |
| FR-008, SC-005 last bar not filled | lastbar() | closesAll(kHalfBar); lengthened >= 1 (planted: line 546 deleted) |

Open points:
- Nothing is built or run. If an engine fails `direct` at the build (for example elision or truncation with no note in a
  cadence chord), that is an engine fault for the lead (spec clarification); the check is not loosened.
- lastbar relies on at least one engine leaving its last note short of the phrase end in a half-bar cadence chord; if
  the build shows 0, the plan is changed (not the threshold) and reported.
- Outcome: converged by reading; no convergence tasks appended. T009 and T014 stay open.
