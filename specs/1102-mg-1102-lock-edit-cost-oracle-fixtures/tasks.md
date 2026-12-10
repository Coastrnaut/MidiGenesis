# Tasks: Independent locked-material and edit-cost oracle (MG-1102)

**Input**: Design documents from `specs/1102-mg-1102-lock-edit-cost-oracle-fixtures/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/

**Tests**: requested (FR-011, R3): fixtures, expectations and planted values are written before the oracle code.

**Rules for every task**: builds and tests only through the token wrappers at below-normal priority, -j 8 (tests
-j 4 --timeout 900); never read the product SMF reader/writer, lock, export or MG-1045 code; MG-1037's
`tests/oracles/fileformat/` files are read, never edited; commit after each phase.

## Phase 1: Setup

- [X] T001 Create `tests/oracles/lock/` and `tests/oracles/lock/contract/{hex,mid}/`; write `tests/oracles/lock/contract/README.md` (sources: S-6 at 41942816c and its sha256, second pass rulings A1/A2; how mid files are derived with `mg_oracle_smf --hex2mid`; how to add a case)

## Phase 2: Foundational (fixtures and expectations before code)

- [X] T002 [P] Hand-type `tests/oracles/lock/contract/hex/b0.hex` (S-6 B0: 480 PPQ, Conductor/Piano/Strings/Bass in S-6's plain encoding, every delta commented with its absolute tick) and the B0-diff outputs `g02.hex` .. `g07.hex`, `g11.hex` (chunks Conductor, Bass, Strings, Piano), `g11b.hex` (Piano name removed), `g11c.hex` (Strings renamed "Piano"), `g12a.hex` (Piano channel 5), `g12b.hex` (Piano program 1), `g13.hex` (tempo 600000 and a second tempo 400000 at 1920), `g15.hex` (s1 pitch 50), `g16.hex` (Strings chunk removed, 3 tracks), `g18.hex` (Bass rewritten: program 34, eight notes 40 43 45 47 48 47 45 43), `g18b.hex` (g18 plus p2 pitch 65), `g19.hex` (g18 with program 33)
- [X] T003 [P] Hand-type `hex/g08_base.hex`, `hex/g08_out.hex` (S-6 B8) and `hex/g21a.hex`, `hex/g21b.hex`, `hex/g21c.hex` (S-6 G21 passages; G21c with key signature FF 59 02 02 00)
- [X] T004 Derive `tests/oracles/lock/contract/mid/*.mid` with `mg_oracle_smf --hex2mid` (build `mg_oracle_smf` through the token first); dump each with `mg_oracle_smf --tuples` and check by eye against S-6's tuple table (record in evidence/fixture-tuples.txt), never adjusting an expected value to the dump
- [X] T005 Write `tests/oracles/lock/contract/expected.json` (`mg.oracle.lock.cases/1`, data-model.md): `s6_source` with sha256 `9fad50fa81aa470d30534d5d94f85d395de802cd299e9d40206251d6fb65ff6c`, `g17_digests` (nine S-6 values), and one case per S-6 case and sub-case: G01-G08, G09 (MG-1037 `fileformat/contract/mid/g09.mid`), G10a-c (MG-1037 g10a/g10b/g10c), G11, G11b, G11c, G12a, G12b, G13, G14 (base `g14_plain`, output `g14_running`, MG-1037), G15 (lock region 960..3840, no scope), G16, G17 x 9 (`fileformat/planted/corrupt_*.mid`), G18, G18b, G19, G20 (no output), G21a-c (scope key check), G22 (empty lock set, output B0); expected values copied from S-6 with the derivation section; one planted wrong value each from S-6's mutation log and the rulings section (29 values); one field per plant (analyze I1-I3: G10a `flag_count` 1, G10b `flag_count` 0, G14 `O_list`, G07 `P_den` 9, G08 `P_den` 1, G16 `P_num` 1, G11b `P_num` 8, G22 `P_defined` true)
- [X] T006 Write `tests/oracles/lock/contract/manifest.sha256` over `expected.json`, `hex/*` and `mid/*` (sha256 of the bytes as committed; `.mid` marked binary in `.gitattributes` if the folder is not already covered)

## Phase 3: User Story 1 - Lock preservation and edit cost (P1)

**Goal**: P, D_lock, scope checks, R_scope, E, E_max and acceptable for G01-G08, G16, G18, G18b, G19.
**Independent test**: `mg_oracle_lock score` on G02 gives P 7/8, D_lock 2, E 6.

- [X] T007 [US1] Write `tests/oracles/lock/lock.h` and `lock.cpp`: case reading from `expected.json` (`metric_family/json.h`), validation with exit 5 (unknown key, negative tick, start >= end, lock track not in base, invalid base, non-integral bar count), L/O selection by lock entry and track name (`locked_program_changed` leaves the track out of O), sorted merge counts (both, lost, added), P unreduced and `P_defined`, O3 quantities, scope checks `program`, `pitch_range`, `notes_per_bar` (exact rational vs decimal string), `bar_count`, result JSON (`mg.oracle.lock.result/1`, fixed key order)
- [X] T008 [US1] Write `tests/oracles/lock/main.cpp`: `score` and `compare` commands per contracts/oracle-lock-cli.md, exit codes 0/1/2/3/5, messages `usage:`, `io error:`, `validation error:`; stdout binary (LF) on Windows

## Phase 4: User Story 2 - File-level edge cases (P1)

**Goal**: G09-G15, G17, G20, G22 by the stated rules.
**Independent test**: G10b gives one `ppq_not_integral` flag and P 0/8, D_lock 8, E 16.

- [X] T009 [US2] In `lock.cpp`: invalid output (parse error with MG-1037's reason text, `ppq_not_integral`, `track_id_ambiguous` file-wide) and missing output scored O = empty, P 0/|L|, D_lock |L|, E E_max, `round_trip_ok` false; `unclosed_note`/`unmatched_off` reported only; tempo-map counts and `changed` (FR-017); region membership by onset (`inRegion`); empty lock set P `0/0` undefined

## Phase 5: User Story 3 - Pinned cases and mutation log (P1)

**Goal**: the contract test with pins, S-6 digest, G17 digests, planted values, defect switches, product leg.
**Independent test**: `oracle.lock_contract` final line.

- [X] T010 [US3] Add the test-only `--plant lifo|overlap|set|reduce|index` switches in `tests/oracles/lock/lock.cpp` (lifo: re-pair the parsed note events last-in first-out inside the lock oracle; overlap: membership by [onset, onset+duration) overlap; set: count distinct tuples; reduce: divide P by its gcd; index: match output tracks by chunk index)
- [X] T011 [US3] Write `tests/oracles/lock/LockContract.cmake`: manifest re-hash, re-derive each `mid/*.mid` from its hex with `mg_oracle_smf --hex2mid` and compare bytes, refuse an `s6_source.sha256` other than the S-6 value, hash the nine G17 files against `g17_digests`; per case run `score` then `compare` (G17: compare the reason with `mg_oracle_smf --check` on the same file); per case `compare --planted` must fail naming the planted field; per switch the whole case set must show at least one mismatch; G21: run `score --theory-notes`, then `mg_oracle_theory check <notes> --profile kk` and compare the key label; optional `-DPRODUCT=` leg; group tally and final line `oracle lock contract: <g>/21 S-6 groups, G22 <n>/1, <k>/<k> planted values rejected, <m>/<m> mutations caught; product: not run (MG-1045)`; log to `<build>/oracles/lock/contract.log`
- [X] T012 [US3] Write `tests/oracles/lock/Register.cmake` (`mg_add_oracle_target(mg_oracle_lock SOURCES main.cpp lock.cpp ../fileformat/smf.cpp ../fileformat/tuples.cpp ../metric_family/json.cpp)`, `oracle.lock_contract` with `-DORACLE`, `-DSMF=$<TARGET_FILE:mg_oracle_smf>`, `-DTHEORY=$<TARGET_FILE:mg_oracle_theory>`, `-DDIR`, `-DROOT`, `-DWORK`, TIMEOUT 300) and include it from `tests/oracles/CMakeLists.txt`; add pin classes for `tests/oracles/lock/contract/*` to `tests/fixtures/pins-manifest.json` (rule plus file entries, class input)

## Phase 6: User Story 4 - Key scope check via the theory oracle (P2)

- [X] T013 [US4] In `lock.cpp`: `key` check kind reports `pc_counts` of the scope notes; `--theory-notes FILE` writes `mg.theory.notes/1` (passage_id = case id, ppq 480, meter from the base, one voice "scope" with range [0,127] and the notes as tick/dur/pitch); G21a-c expect pc_counts from S-6 and the key labels C major, A minor, C major

## Phase 7: Polish & Cross-Cutting

- [X] T014 Write `tests/oracles/lock/PROTOCOL.md` (Author, Date, Sources read, Not read, R1-R7 table with an `| R2 case |` row, divergence rule, open items G21d and P04/P06) and reconfigure (`cmake --preset windows-msvc-ninja`)
- [X] T015 Build `mg_oracle_lock`, `mg_oracle_smf`, `mg_oracle_theory` through the build token; run `oracle.lock_contract`, `governance.oracle_independence`, `governance.r6_pin_manifest`, `^oracle\.`, `^(governance|docs)\.` through the test token (-j 4 --timeout 900); logs to `specs/1102-mg-1102-lock-edit-cost-oracle-fixtures/evidence/`; classify failures (known integ items: r8_dispositions, r8_spec_readers, r8_loc_census, EBR-007)
- [X] T016 Scope check (FR-015, FR-016): no diff under `src/`, `include/`, `scripts/experiments/`, `tests/oracles/fileformat/`, `cmake/OracleIndependence.cmake` since the MG-1037 merge; grep the driver for out/ or holdout paths; record `evidence/scope.txt`
- [X] T017 Report to the lead: the open items (G21d, product leg pending MG-1045, provisional rulings) and the PROTOCOL path for research's R7 review

## Dependencies & Execution Order

- Phase 2 before any code (goldens first). T004 needs `mg_oracle_smf` built. T005 needs T002-T004 file names.
- US1 (T007-T008) before US2 (T009) and US4 (T013), all in lock.cpp, so sequential. T010-T012 after T009.
- T014-T017 last.

## Parallel Opportunities

- T002 and T003 (different hex files). T014's PROTOCOL text can be drafted beside T007.

## Implementation Strategy

MVP: Phase 2 + US1 (G01-G08 on the oracle side). Then US2, US3 (driver, the acceptance test), US4.

## Phase 8: Convergence

- [X] T018 Wire the product leg in `tests/oracles/lock/LockContract.cmake`: with `-DPRODUCT=<mg_evidence>`, for every non-G21 case write an `mg.kit.locks/1` file from the case (lock entries, scope range, and the brief inputs N_base, N_scope and scope-check verdicts taken from the oracle's own result), run `kit check --case ID --base --output --locks --out`, compare each oracle field with the product field (name map P_defined -> p_defined) and record MATCH/MISMATCH per field in the log; run `kit compare` over all cases as a cross-check; check every planted value against the product (the product must not give the planted value); G21 key checks reported "not in product" per FR-011, US3/AC4 (missing)
- [X] T019 Add `tests/oracles/lock/product-divergences.json` (case, field, observed, proposed class, status "pending research ruling"); the product leg reports a listed disagreement KNOWN, fails on an unlisted disagreement and on a listed entry that agrees again (stale); no expected value or tolerance changes per FR-011, PROTOCOL divergence rule (missing)
- [X] T020 Final line `product: <p>/<p> cases, <q>/<q> planted` (agreeing cases counting KNOWN divergences, planted values the product does not reproduce), with the divergence count named per FR-013, contracts/expected-json.md (partial)
- [X] T021 Register the product run in `tests/oracles/lock/Register.cmake` (`-DPRODUCT=$<TARGET_FILE:mg_evidence>` when the target exists; oracle target still links no product code) per FR-011, FR-016 (partial)
- [X] T022 Update `tests/oracles/lock/PROTOCOL.md` (R2 row: product method named by MG-1045; product inputs that are not product computations: N_base, N_scope, check verdicts; divergence list and open items) and run the targeted tests (`oracle.`, `governance.oracle_independence`, `evidence.r8_kit_`, `^(governance|docs)\.`) with logs in evidence/ per FR-014 (partial)

## Phase 9: Research positions a6 (2026-12-10)

Source: `docs/lab/research-review-audit/agents-1210/a6-r8-1102-1103-1083h-draft.md` at research/paper c2b002b01
(rulings-2026-12-10.md section 23).

- [X] T023 Spec and plan updated: section "Research positions a6", G21d clarification, FR-013, FR-014, SC-002 (30 planted values), Assumptions
- [X] T024 Type `tests/oracles/lock/contract/hex/g21d.hex` (G21 form, 8 notes 62 69 67 64 62 69 67 69, 2 bars), derive `mid/g21d.mid` with `mg_oracle_smf --hex2mid`, add the G21d case to `expected.json` (pc counts, D major, planted D minor), rewrite `manifest.sha256`, update the pin count in `tests/fixtures/pins-manifest.json`, and the 30-planted check and G21d log line in `LockContract.cmake`
- [X] T025 PROTOCOL.md: SMF 1.0 named as the tuple layer's one-route standard; the multisets row says the product method is not known to the oracle author; the key row names the `key.estimate` R2 exception; a "Not compared" list in the product leg citing S11-8; research positions and open items
- [X] T026 After MG-1045's a6 fixes: move PL-01..PL-05 to `resolved` in `product-divergences.json` (the driver reads only `divergences`) and confirm the product leg agrees on every compared field
- [X] T027 Run `oracle.lock_contract` (with the product leg), `governance.oracle_independence`, `governance.r6_pin_manifest`, `^oracle\.` and `^(governance|docs)\.` through the test token; record the results here
  Results 2026-12-10 (slot-3, round8/r8-positions-a6, Release Ninja, test token): oracle.lock_contract passed (21/21 S-6 groups, G22 1/1, 30/30 planted, 5/5 mutations; product 35/35 cases, 0 divergences); evidence.r8_kit_ 49/49 (ver 7/7, ctl 6/6: n1n3, n2n4, p1p2, expect OK, 67 fields 0 mismatches); ^(governance|docs|oracle)\. 471/472, the one failure governance.r6_evidence_build_record EBR-007 (known integ item: build inputs changed after the freeze by Round 8 integ commits, none of this branch's files); midi|smf|evidence.r8_kit_ area run 102/102.
