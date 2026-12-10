# Implementation Plan: Kit paired checks and blind listening packet (MG-1045)

**Branch**: `round8/mg-1042-1110-expkit` | **Date**: 2026-12-09 | **Spec**: [spec.md](spec.md)

## Summary

KIT-04/05 in `mg_evidence`: `kit check` (product-side tuples, P, D_lock, E, round trip, faults), `kit compare`
(product vs oracle JSON), `kit paired` (exact paired report over all planned units) and `kit packet` (blind listening
folder, key outside, leak scan). Pipelined: implement after MG-1044.

## Technical Context

**Language/Version**: C++20, standard library only.

**Primary Dependencies**: mg_core `readSmf`/`writeSmf` (include/midigenesis/midi/smf.h) for the product import and
re-import, with `ReadLimits::refuseDataAfterEot` (added 2026-12-10, default off so the app import and every other
reader keep their behaviour and bytes) in the scoring path; `mcnemarExact` and `signTest` (include/midigenesis/analysis/experiment_stats.h, the C++ port of the
stats methods; MG-1047 extends these); MG-1043 `mg.kit.order/1`; MG-1044 record reader.

**Storage**: outputs where named; packet folder and key file.

**Testing**: `tests/evidence/kit/verify.cmake` with hand-table fixtures (G01-G20, T1-T8 MIDI built by a small planted
generator script in CMake from hex event lists, so no product code writes the goldens) and planted packet pairs.

**Target Platform**: Windows x64 (record), Linux and macOS (development).

**Project Type**: CLI tool commands.

**Performance Goals**: none.

**Constraints**: no include of `tests/oracles/**` (FR-004, checked by a test that scans the sources); Qt-free;
network-free; deterministic.

**Scale/Scope**: about 1,100 lines of C++ in 4 files; about 40 fixtures.

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native toolchains | standard C++ | pass |
| II Offline, deterministic | seeded label order; exact integer arithmetic | pass |
| III Modular, safe | product and oracle kept apart; compare computes nothing | pass |
| IV MIDI correctness | product SMF import; round trip; PPQ scaling exact | pass |
| V Test-first evidence | hand goldens from rev10 tables | pass |
| VI Honest quality | all-attempt denominator; no invented responses; no aesthetic score | pass |
| VII Privacy | leak scan; key outside the listener folder | pass |

Post-design re-check: pass.

## Project Structure

```text
tools/evidence/kit/verify/check.cpp      kit check (tuples, lock set, P, D_lock, E, faults, validity and re-import)
tools/evidence/kit/verify/compare.cpp    kit compare
tools/evidence/kit/verify/paired.cpp     kit paired
tools/evidence/kit/packet/packet.cpp     kit packet (copy, strip, order, index, answers, key, leak scan)
tests/evidence/kit/verify.cmake          modes check_g, check_t, roundtrip, compare, paired, faults, packet, boundary
tests/evidence/kit/verify/{g,t,paired,faults,packet}/  fixtures and expected.json
```

**Structure Decision**: folders `verify` and `packet` as the plan entry names; MG-1045 owns both.

## Test plan

| Test | Covers |
|---|---|
| `evidence.r8_kit_ver_check` | FR-001, FR-002, SC-001 (G table, T1-T8) |
| `evidence.r8_kit_ver_roundtrip` | FR-003, SC-001 |
| `evidence.r8_kit_ver_compare` | FR-005, SC-002 |
| `evidence.r8_kit_ver_paired` | FR-006, SC-003 |
| `evidence.r8_kit_ver_faults` | FR-007, SC-004 |
| `evidence.r8_kit_ver_packet` | FR-008, FR-009, FR-010, SC-005 |
| `evidence.r8_kit_ver_boundary` | FR-004 (no oracle include in tools/evidence/kit/verify) |

## Complexity Tracking

None.

## Divergence notes (implement, 2026-12-10)

- **Track id in the tuple.** The tuple's track is the track's name (its first meta 0x03) when it has one, else its
  0-based index as text. With a plain index, G11 (tracks reordered, P 8/8) cannot hold; the S-1 cases T1-T8 have
  unnamed tracks and show `"1"`. Reported to research for the oracle spec (rev10 S-1 says "track id").
- **Fixtures as hex listings.** CMake cannot write binary bytes, so each planted SMF is a commented hex listing
  (`tests/evidence/kit/verify/**/*.hex`) turned into bytes at test time by the test helper `mg_kit_hex2bin`
  (tests/evidence/kit/hex2bin, not product code) and pinned in `verify/midi.sha256`. The listings were written once
  by a throwaway script from event lists; the expected values are typed from the rev10 tables.
- **`--key-file`, not `--key`.** The mg_evidence argument guard refuses any option whose name ends in `key` as a
  possible credential, so `kit packet` takes the key path as `--key-file FILE` (contract `--key FILE`).
- **Results file.** `kit paired --results` reads `mg.kit.check_results/1`: `results[{attempt_id, status, check}]`
  plus `no_output{<brief id>: {E, D_lock}}` (the no-output values E_max and |L| of each brief); a planned attempt
  without a row is `missing`. The pairing unit is the plan's `pair_key`.
- **Sign-test p-value.** The F33 port computes the binomial tail in log space (Python parity), so 74/256 prints as
  0.28906249999999944; the test compares 6 decimals. McNemar is exact (0.125).
- **Planted leak.** File names are always neutral, so the planted leak is the arm id in a program-name meta event
  (0x08), which the copy keeps (only 0x01-0x07, 0x7F and SysEx are stripped); the scan catches it.
- **No output.** `round_trip_ok` is false when there is no output (REV-14 4.1), as for a failed import.

### FR-002 against rev14-new-study-protocol-draft.md (T021, at 48db4314e, section 4.1-4.2)

The draft moved: the formulas are now at lines 205-255, not 77-114. Differences for research (the S-2 table decides
and every S-2 row holds under the implemented rules):
1. The draft's `R_scope` is N_scope or 0 (E = D_lock + R_scope); the spec's `R_scope` is the number of failing scope
   checks and E adds N_scope when it is above 0. E is the same; the field meaning differs, so an oracle writing the
   draft's `R_scope` would mismatch on `R_scope` only.
2. The draft makes a failed round trip part of "acceptable" and prices it at E_max ("export invalid (check 1
   fails)"); the spec (FR-002) uses the round trip only for `round_trip_ok`. No S-2 row has a parsing output whose
   round trip fails, so the table cannot decide; implemented as the spec says, open question for research.
3. Agreements: P as unreduced integers, P = 0/|L| and D_lock = |L| for no output, P = 0/0 undefined for |L| = 0,
   E_max = N_base + N_scope, acceptable exactly when E = 0 (with the spec's rule, E = 0 iff acceptable for parsing
   outputs).

## Research positions a6 (2026-12-10)

Research's rulings on MG-1102's product leg (`docs/lab/research-review-audit/agents-1210/a6-r8-1102-1103-1083h-draft.md`
section 1 at research/paper c2b002b01, adopted in `rulings-2026-12-10.md` section 23) close the divergence notes
above. Changes in `tools/evidence/kit/verify/check.cpp` (spec Clarifications, Session 2026-12-10):

1. `R_scope` = 0 or `N_scope` (S-6 R-E1, REV-14), `N_scope` for an invalid or missing output; new
   `scope_checks_failed` (PL-01; FR-002 divergence 1 above resolved for the draft wording).
2. Invalid output (S-6 R-P3, rulings 1 and 3): missing, import failure, `ppq_not_integral`, `track_id_ambiguous`;
   scored O empty, `E` = `E_max` (PL-02, PL-03). Divergence 2 above: "acceptable" now requires `round_trip_ok`, the
   S-6 validity verdict.
3. Track id = first track-name text only; unnamed or duplicate-named tracks with notes are ambiguous; an unnamed
   track's tuples still show its index as text for reporting (S-1 T1-T8), never as a scoring fallback (PL-03).
4. Tuple carries the track's first program (R-T1); `locked_program_changed` leaves the track out of O (PL-04).
5. Scoring-path import with `refuseDataAfterEot` (`midi.data_after_eot`, PL-05); `mg::midi::readSmf` default stays
   tolerant.
6. `round_trip_ok` = S-6 validity; the write and re-import check is `reimport_equal` (O4).

Not done here (lead allots a new id): the product computing `N_base`, `N_scope` and the scope-check verdicts, which
S11-8 requires; `kit check` keeps taking them as inputs.
