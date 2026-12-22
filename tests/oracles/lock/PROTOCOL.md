# Protocol: independent locked-material and edit-cost oracle `mg_oracle_lock` (MG-1102)

Author: G12 agent session (Round 8 group G11, independent oracles); did not write the product lock checks, the product SMF reader or writer, or MG-1045
Date: 2026-12-10
Sources read: `docs/lab/research-review-audit/s6-golden-cases.md` at research/paper 41942816c (sha256 9fad50fa…ff6c; rules R-T1, R-T2, R-T3, R-P1, R-P2, R-P3, R-R1, R-M1, R-E1, R-L0, the four research rulings, cases G01-G22 and the mutation log); `goldens-second-pass.md` (rulings A1, A2); `rev10-round8-handoff.md` sections 3, 7 and 8 (S-2, S-6, S-7); `docs/lab/round8/oracle-independence.md` (R1-R7); MG-1037's independent oracle sources `tests/oracles/fileformat/smf.h`, `smf.cpp`, `tuples.h`, `tuples.cpp` (read and reused, not edited) and the MG-1037 contract fixtures named in `contract/expected.json`; `tests/oracles/metric_family/json.h` (shared oracle JSON reader); the theory oracle's command line and its notes format (`tests/oracles/theory/main.cpp`, `passage.cpp`, MG-1049)
Not read: the product SMF reader and writer (`src/midi/**`, `include/midigenesis/midi/**`), the product lock and transaction code (`src/workspace/**` lock checks, `src/core/**` locks), the product export code (`src/export/**`), any MG-1045 code; no product output was used to set an expected value

## Rules (R2 case per rule)

| Rule | Oracle algorithm | S-6 source | R2 case |
|---|---|---|---|
| tuple (R-T1, R-P1, R-P2) | MG-1037's tuple layer: FIFO pairing per channel and key, ticks scaled by exact integer arithmetic, `ppq_not_integral` on a remainder | section 0 | the one-route standard is SMF 1.0 (MMA Standard MIDI File 1.0, RP-001); separate code from the product reader (R1); no second published method, so anchored by the hand goldens G09, G10, G14 (R3) |
| track identity (R-T2, ruling 1) | first track-name text; `track_id_ambiguous` on an unnamed or duplicate name of a track with notes | ruling 1 | rule taken from the research text, not from the product; goldens G11, G11b, G11c |
| program on a locked track (ruling 2, A1) | `locked_program_changed`; the track's notes left out of O | ruling 2 | goldens G12a, G12b |
| multisets, P and D_lock (R-M1, R-L0) | sorted merge of the sorted L and O tuple lists; P never reduced; 0/0 undefined | R-M1, ruling 4 | the product side is MG-1045 `mg_evidence kit check`; its method is not known to the oracle author (C++ not read), so R3 carries the weight (compared by the product leg below); goldens G01-G08, G16, G22 |
| invalid or missing output (R-P3, ruling 3) | O empty, P = 0/|L|, D_lock = |L|, E = E_max | ruling 3 | goldens G10b, G10c, G17, G20 |
| region membership (R-R1) | onset only, half-open | R-R1 | golden G15 |
| edit cost and scope checks (R-E1) | N_base, N_scope, E_max, R_scope all-or-nothing, notes per bar as exact integer cross products | R-E1 | goldens G18, G18b, G19 |
| key scope check | not computed here: the scope notes go to `mg_oracle_theory` (MG-1049, `kk` profile: Krumhansl-Kessler with Pearson matching, table `docs/lab/engineering/rounds/round6/contracts/theory-definitions.md` 12.1, the disclosed shared derivation) | G21 | under the accepted `key.estimate` R2 exception (research second review, three conditions): same procedure as the product, independent implementation; the KEY verdict feeds R_scope and E, so product-oracle agreement on KEY shows implementation fidelity only and the KEY goldens (G21a-d, theory 12a-12d) carry the correctness weight; goldens G21a-c and G21d (computed KK case, research a6 2.1) |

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

## Research positions applied (a6, 2026-12-10)

Source: `docs/lab/research-review-audit/agents-1210/a6-r8-1102-1103-1083h-draft.md` at research/paper c2b002b01,
adopted as research's positions in `rulings-2026-12-10.md` section 23. Applied by the Round 8 a6-positions pass
(engineering), which edited MG-1045's `kit check` (product side) and this folder's fixtures and text; no oracle
algorithm in `lock.cpp` was changed and no expected value was taken from product output.

- G21d: research's computed KK case (a6 2.1; `g21d-key-profile.md` 5.1), typed as `hex/g21d.hex` in G21's form:
  8 quarter notes 62 69 67 64 62 69 67 69 on Piano, scope [0, 3840), pc counts [0,0,2,0,1,0,0,2,0,3,0,0], key D
  major; planted D minor ("AS profile used in place of KK"). Label: computed, no published example. It counts inside
  group G21 (30 planted values).
- O5 profile source: `kk` (above); `as` stays retired (MG-1049 refuses it); no third profile is in the oracle scope.
- Rulings 1-4 and A1/A2: research proposes them unchanged for P04/P06 (a6 2.2). They stay provisional until the P06
  protocol document is committed with them; then "provisional" is dropped by wording note.
- R7 review (a6 2.3): O1-O3 (tuples, locks, edit cost) PASS with the three minors fixed here (SMF 1.0 named, the
  product method row, the KEY exception row). The O5 scope-check layer is NOT YET for the 400 USD study: it is
  acceptable for the dev controls and RC1 use, and needs the R14 section 2 alignment (a MG-1102 follow-up under a new
  id: an empty RANGE window fails, BARS from the output's T_end, KEY over every non-DRUMS scope track with a tie,
  empty or flat result as fail, D3 open window after P04/P06; research writes the goldens first) and the product-side
  scope checks (MG-1130, Product leg) before P06.
- Product divergences PL-01..PL-05: ruled by research as product-side defects (PL-01 a product spec defect) and fixed
  in MG-1045's `kit check`; see Product leg.

## Open items

- R14 alignment of the scope-check layer (follow-up id, above), and research's definition of "not enough notes" for
  KEY (proposal: empty or flat distribution only).
- P06: the rulings become binding only when the P06 protocol is committed with them.
- Product-side N_base, N_scope and scope-check verdicts (S11-8): built by MG-1130 (Product leg, below). No study
  claim cites S11-8 before MG-1130 is recorded pass.

## Product leg (S-3, MG-1102 T018-T022, 2026-12-10)

Run with `-DPRODUCT=<mg_evidence>` (registered whenever `mg_evidence` is built). Written after MG-1045 was merged
(origin/round8/mg-1042-1110-expkit at da5adfc94); the driver author read MG-1045's spec, contracts/cli.md,
data-model.md, plan.md divergence notes and its test fixtures, not its C++ code. `mg_oracle_lock` is unchanged and links
no product code; the product is only run as a separate process by `ProductLeg.cmake`.

- Per case, the driver writes an `mg.kit.locks/1` file from the case: the lock entries (a track-less range entry, G15,
  is given once per base track holding notes, names from `mg_oracle_smf --tuples`) and the case's scope (track, range)
  with its checks and their targets, verbatim. A key check has no target in the case, so the driver gives it the
  case's research golden `expect.key`. Since MG-1130 `kit check` computes `N_base`, `N_scope`, `E_max` and every
  verdict on its own tuples and refuses a file that gives them.
- Compared (oracle -> product): `P_num`, `P_den`, `P_defined` -> `p_defined`, `D_lock`, `L` -> `L_size`, `O` -> `O_size`,
  `R_scope`, `N_base`, `N_scope`, `E`, `E_max`, `acceptable`, `round_trip_ok`, and each scope check `checks.<id>`
  (pass/fail); G21: the product's pitch-class counts against the oracle's `pc_counts` and its key label against the
  label `mg_oracle_theory check --profile kk` gives. A field the oracle does not score (null) is skipped. Each planted
  value of a compared field, and each planted key label of G21, must not be what the product gives; `flag_count` and
  `O_list` plants are not in the product.
- `kit compare` runs over the same pairs as a cross-check; every mismatch it reports must be one the driver found.
- Not compared: the product's O4 re-import check (`reimport_equal`), which has no oracle counterpart. Until MG-1130
  (2026-12-21) N_base, N_scope, E_max and the verdicts were inputs taken from the oracle's result and were not compared
  (the S11-8 coverage gap, research a6 section 1, "Second finding"); MG-1130 closes it.
- First run (2026-12-10): 341 fields over 35 cases, 55 disagreements, all listed in `product-divergences.json` as
  PL-01 (`R_scope` meaning: count of failing checks against S-6's all-or-nothing N_scope; E agrees), PL-02
  (`ppq_not_integral` output scored instead of invalid, G10b/G10c; the product gives G10c's planted E = 4), PL-03
  (track identity by name else index, no `track_id_ambiguous`, G11b/G11c), PL-04 (locked program change kept in O,
  G12b; the product gives the planted D_lock = 0) and PL-05 (data after End Of Track accepted by the product reader,
  G17_data_after_eot). Each was proposed with a class; no expected value or tolerance was changed. A listed entry that
  agrees again or is not observed fails the run.
- Research rulings (a6 section 1, adopted c2b002b01) and the product fixes in MG-1045 `kit check` (2026-12-10):
  - PL-01: product spec defect (MG-1045 FR-002 redefined the field against S-6 R-E1 and REV-14). `R_scope` now carries
    S-6's meaning (0 when every check passes, else N_scope; N_scope for an invalid or missing output); the count of
    failing checks moved to `scope_checks_failed`.
  - PL-02: product defect against ruling 3. An output with `ppq_not_integral` is invalid: O empty, P 0/|L|,
    D_lock |L|, E = E_max. No rounding rule is added.
  - PL-03: SMF spec gap (SMF 1.0 has no track identifier) filled by ruling 1; product defect against it. The index
    fallback is gone from scoring: an unnamed or duplicate-named track holding notes gives `track_id_ambiguous` and an
    invalid output.
  - PL-04: product defect against R-T1 and ruling 2 with A1. The program is in the product tuple; a locked track whose
    program changed is flagged `locked_program_changed` and its notes are left out of O (MG-1045 FR-007 changed).
  - PL-05: decided by S-6 G17's scoring contract (SMF 1.0's own strictness here is unverified; research reads the text
    before the paper cites it). The scoring path reads with `refuseDataAfterEot` (`midi.data_after_eot`); the app's
    import stays tolerant.
  - `round_trip_ok` split: the product's `round_trip_ok` is S-6's verdict (the output parses with no defect flag); the
    product write and re-import check is `reimport_equal`.
  After the fixes `product-divergences.json` lists no open divergence (the ruled entries are kept under `resolved`);
  any disagreement now fails the run.

## Divergence

A difference between this oracle and the product or a golden is classified as one of: product defect, oracle defect,
spec ambiguity. Engineering proposes the class with S-6's written rule and the evidence; research rules. An oracle
defect is fixed only under a dated deviation entry and every leg (goldens, planted values, switches) is rerun. No
silent golden or oracle edit.
