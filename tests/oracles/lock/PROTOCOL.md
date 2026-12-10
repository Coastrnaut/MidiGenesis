# Protocol: independent locked-material and edit-cost oracle `mg_oracle_lock` (MG-1102)

Author: G12 agent session (Round 8 group G11, independent oracles); did not write the product lock checks, the product SMF reader or writer, or MG-1045
Date: 2026-12-10
Sources read: `docs/lab/research-review-audit/s6-golden-cases.md` at research/paper 41942816c (sha256 9fad50fa…ff6c; rules R-T1, R-T2, R-T3, R-P1, R-P2, R-P3, R-R1, R-M1, R-E1, R-L0, the four research rulings, cases G01-G22 and the mutation log); `goldens-second-pass.md` (rulings A1, A2); `rev10-round8-handoff.md` sections 3, 7 and 8 (S-2, S-6, S-7); `docs/lab/round8/oracle-independence.md` (R1-R7); MG-1037's independent oracle sources `tests/oracles/fileformat/smf.h`, `smf.cpp`, `tuples.h`, `tuples.cpp` (read and reused, not edited) and the MG-1037 contract fixtures named in `contract/expected.json`; `tests/oracles/metric_family/json.h` (shared oracle JSON reader); the theory oracle's command line and its notes format (`tests/oracles/theory/main.cpp`, `passage.cpp`, MG-1049)
Not read: the product SMF reader and writer (`src/midi/**`, `include/midigenesis/midi/**`), the product lock and transaction code (`src/workspace/**` lock checks, `src/core/**` locks), the product export code (`src/export/**`), any MG-1045 code; no product output was used to set an expected value

## Rules (R2 case per rule)

| Rule | Oracle algorithm | S-6 source | R2 case |
|---|---|---|---|
| tuple (R-T1, R-P1, R-P2) | MG-1037's tuple layer: FIFO pairing per channel and key, ticks scaled by exact integer arithmetic, `ppq_not_integral` on a remainder | section 0 | separate code from the product reader (R1); no second published method, so anchored by the hand goldens G09, G10, G14 (R3) |
| track identity (R-T2, ruling 1) | first track-name text; `track_id_ambiguous` on an unnamed or duplicate name of a track with notes | ruling 1 | rule taken from the research text, not from the product; goldens G11, G11b, G11c |
| program on a locked track (ruling 2, A1) | `locked_program_changed`; the track's notes left out of O | ruling 2 | goldens G12a, G12b |
| multisets, P and D_lock (R-M1, R-L0) | sorted merge of the sorted L and O tuple lists; P never reduced; 0/0 undefined | R-M1, ruling 4 | the product side is MG-1045 `mg_evidence kit check` (its C++ not read; compared by the product leg below); goldens G01-G08, G16, G22 |
| invalid or missing output (R-P3, ruling 3) | O empty, P = 0/|L|, D_lock = |L|, E = E_max | ruling 3 | goldens G10b, G10c, G17, G20 |
| region membership (R-R1) | onset only, half-open | R-R1 | golden G15 |
| edit cost and scope checks (R-E1) | N_base, N_scope, E_max, R_scope all-or-nothing, notes per bar as exact integer cross products | R-E1 | goldens G18, G18b, G19 |
| key scope check | not computed here: the scope notes go to `mg_oracle_theory` (MG-1049, KK profile) | G21 | the R2 case of MG-1049 applies; goldens G21a-c, G21d pending research |

R4 (parity with an earlier oracle) is not applicable: no earlier lock or edit-cost oracle exists, Python or C++. The
pinned goldens (R3) and the mutation log are the independence evidence. R6: every quantity is an integer or an exact
rational; nothing has a tolerance.

## Shared code (disclosed)

- `tests/oracles/fileformat/smf.cpp` and `tuples.cpp` (MG-1037) are compiled into this target. They are independent
  oracle sources, not product code; MG-1037's own contract test and parity test cover them. A defect there would hit
  both oracles; MG-1037's byte fixtures (G09, G10, G14, G17) are the shared anchor.
- `tests/oracles/metric_family/json.cpp` is the oracle family's own JSON reader (MG-843).
- The target is created by `mg_add_oracle_target` and is in the guard's real list (`governance.oracle_independence`).
  The lock folder is not a strict folder (no change to `cmake/OracleIndependence.cmake`, shared file order S18); this
  file still carries the rule (c) fields.

## Fixtures

- `contract/hex/*.hex`: hand-typed S-6 listings, one commented line per event with its absolute tick; `mid/*.mid` are
  their bytes (`mg_oracle_smf --hex2mid`), re-derived and compared by the test. G09, G10a-c and G14 use MG-1037's
  fixtures; G17 uses MG-1037's nine planted corrupt files, whose sha256 values must equal S-6's.
- `contract/expected.json`: every expected value copied from S-6 with its section as `derivation`; one planted wrong
  value per S-6 mutation-log row plus G11b, G11c and G22 (29). Where S-6 writes a planted value over two fields
  (8/9, 1/1, 1/2, P = 1) it is planted in the one field that differs (analyze I3).
- `contract/manifest.sha256`: LF-normalised text digests of `expected.json` and `hex/*`, byte digests of `mid/*`.

## Defect switches (test only)

`--plant lifo` (last-in first-out pairing inside this oracle), `overlap` (membership by overlap), `set` (distinct
tuples), `reduce` (P reduced by its gcd), `index` (tracks matched by chunk index). The test requires each to make at
least one case fail; the log names the cases (G14, G15, G08, G16 and others, G11).

## Open items

- G21d: pending research (the O5 profile source, S-6 G21d).
- Rulings 1-4 and A1/A2 are provisional until P04/P06; a changed ruling changes the affected expected values first.
- Product divergences PL-01..PL-05 (`product-divergences.json`) wait for research rulings (see Product leg).

## Product leg (S-3, MG-1102 T018-T022, 2026-12-10)

Run with `-DPRODUCT=<mg_evidence>` (registered whenever `mg_evidence` is built). Written after MG-1045 was merged
(origin/round8/mg-1042-1110-expkit at da5adfc94); the driver author read MG-1045's spec, contracts/cli.md,
data-model.md, plan.md divergence notes and its test fixtures, not its C++ code. `mg_oracle_lock` is unchanged and links
no product code; the product is only run as a separate process by `ProductLeg.cmake`.

- Per case (G21 excluded: the product has no key check), the driver writes an `mg.kit.locks/1` file from the case: the
  lock entries (a track-less range entry, G15, is given once per base track holding notes, names from
  `mg_oracle_smf --tuples`), the scope range, and the brief inputs `N_base`, `N_scope` and the scope-check verdicts.
  `kit check` takes those three as inputs and does not compute them, so they are taken from the oracle's result and
  `N_base`, `N_scope`, `E_max` and the verdicts are not compared.
- Compared (oracle -> product): `P_num`, `P_den`, `P_defined` -> `p_defined`, `D_lock`, `L` -> `L_size`, `O` -> `O_size`,
  `R_scope`, `E`, `acceptable`, `round_trip_ok`; a field the oracle does not score (null) is skipped. Each planted
  value of a compared field must not be what the product gives; `flag_count`, `O_list` and `key` plants are not in the
  product.
- `kit compare` runs over the same pairs as a cross-check; every mismatch it reports must be one the driver found.
- First run (2026-12-10): 341 fields over 35 cases, 55 disagreements, all listed in `product-divergences.json` as
  PL-01 (`R_scope` meaning: count of failing checks against S-6's all-or-nothing N_scope; E agrees), PL-02
  (`ppq_not_integral` output scored instead of invalid, G10b/G10c; the product gives G10c's planted E = 4), PL-03
  (track identity by name else index, no `track_id_ambiguous`, G11b/G11c), PL-04 (locked program change kept in O,
  G12b; the product gives the planted D_lock = 0) and PL-05 (data after End Of Track accepted by the product reader,
  G17_data_after_eot). Each is proposed with a class and waits for a research ruling; no expected value or tolerance
  was changed. A listed entry that agrees again or is not observed fails the run.

## Divergence

A difference between this oracle and the product or a golden is classified as one of: product defect, oracle defect,
spec ambiguity. Engineering proposes the class with S-6's written rule and the evidence; research rules. An oracle
defect is fixed only under a dated deviation entry and every leg (goldens, planted values, switches) is rerun. No
silent golden or oracle edit.
