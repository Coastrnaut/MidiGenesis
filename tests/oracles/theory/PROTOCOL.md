# Protocol: independent theory oracle `mg_oracle_theory` (MG-1049, MG-1050)

Author: G12 agent session (Round 8 group G11, independent oracles); did not write the product theory checkers (MG-728, MG-736, MG-885..887) or the Python reference
Date: 2026-12-09
Sources read: `scripts/experiments/theory_reference/theory_reference.py` (version 3, the independent research reference that this program ports, read in full); `docs/lab/engineering/rounds/round6/contracts/theory-definitions.md` (sections 2-16, worked examples 7a-7c, 11a-11g, 12a-12d); the version 2 definitions (`theory-definitions-v2.md`) and amendments 1 and 2 as the reference cites them (V5-V8, V11, V13, RD-V2-1..7, A2; the files themselves were not opened); the fixture contract (`theory-fixtures.md`) and the reference protocol (`theory-reference-protocol.md`) through the MG-1049 spec, plan and research summaries (not opened); `tests/oracles/metric_family/json.h` (shared oracle JSON reader); the CPython 3.12 documentation as remembered by the author for the emulated behaviour (json.dumps layout, float repr, round, compensated sum), checked by the port-fidelity run below
Not read: `src/theory/**`, `src/analysis/key_estimate.cpp`, `include/midigenesis/theory/**`, `include/midigenesis/analysis/key_estimate.h`, `src/cli/studio/studio_theory.cpp`; Krumhansl 1990, Krumhansl and Kessler 1982, Temperley 1999 and 2007, Albrecht and Shanahan 2013 (primary profile tables)

## Rules (rule R2 case per rule)

| Rule id | Oracle algorithm | Definitions | R2 case |
|---|---|---|---|
| vl.parallel_fifths, vl.parallel_octaves_unisons | every pair, transitions without rests, motion class from signed moves and interval classes | 3, 4 (D5) | port of an independent reference (research's Python, written from the definitions) |
| vl.hidden_outer | outer pair, similar motion into class 0 or 7, neither voice stepping | 5 (D2) | port of an independent reference |
| vl.voice_crossing | adjacent pairs, runs of inverted pair onsets; version 2 persistence of one beat | 6 (D1), V6 | port of an independent reference |
| vl.spacing_upper | adjacent pairs without the lowest voice, runs wider than 12; version 2 pop severity | 7, V7 | port of an independent reference |
| vl.range | every note against its voice range | 8 | port of an independent reference |
| vl.dim_to_perfect_fifth | similar motion from class 6 to class 7 (version 2) | V11 | port of an independent reference |
| vl.unresolved_leading_tone, vl.unresolved_seventh | changes of function; version 1 steps 2-4; version 2 tendency note and ornamented resolution, A2 | 9, 10, V5, V8, A2 | port of an independent reference |
| cad.type | the section 11 table in row order with iac_reason and none_reason | 11 (D3) | port of an independent reference |
| key.estimate | duration pitch-class vector, Pearson against the 24 rotations, ties at 1e-9 (D7) | 12, 12.1-12.3 | **R2 exception** (for research's ruling): the same Krumhansl-Schmuckler Pearson procedure as the product; mitigated by worked examples 12a, 12c and 12d as goldens and the planted wrong-rotation switch (`--plant rotation`) |

## Shared derivations (disclosed)

- One definitions text serves the product, the Python reference and this oracle.
- The profile table (`kk`, `temperley`) is shared with the product (`key_estimate.cpp:17-21`, per research; not opened) and the Python reference. It was typed by hand from
  `theory-definitions.md` heading "12.1 Profiles" (the eng-support copy numbers it 10.1) and compared value by value
  with that text; research's cross-check (music21, Essentia, partitura, 48/48 equal; primary locators Krumhansl 1990
  p. 30 and Temperley 2007 Table 6.1 p. 86 not read) sits as a comment beside the table in `rules.cpp`. The oracle
  therefore checks rotation, correlation, ties and argmax, not the profile values. Upgrade when a primary table is read.
- The shared-constant guard (rule b) cannot see the profile tables: their values have fewer than 8 digits.
- Development passages that come from the product fixture generator are a known shared input (MG-1050 parity log
  header `shared-input`).
- MG-1050's parity (`oracle.theory_parity`) shows port fidelity to the frozen Python reference, not correctness: it
  checks the reference files against the frozen list of `docs/lab/engineering/rounds/round6/contracts/theory-reference-protocol.md`
  ("Frozen hashes") first; the hand goldens of `contract/` are the independent anchor.
- Retired profile `as`: not ported. `--profile as` exits 2 with "profile as is retired from the oracle scope; no
  primary claim uses it; port with the G21d values if one ever does" (research interim ruling).

## Not in the oracle

| Product function | Reason |
|---|---|
| `bass_weight` (key estimate parameter) | product parameter (MG-736); the oracle reports the plain procedure's 1.0 as the reference does |
| `final_root_boost` (key estimate parameter) | product parameter (MG-736); the oracle reports none (null) as the reference does |
| chord labeller (chord map from notes) | not part of the reference; the chord map is an input of mg.theory.notes/1 |
| profile `as` | retired (above) |

## Shared code

`tests/oracles/metric_family/json.cpp` (the oracle family's own minimal JSON reader, MG-843) is shared oracle test
code, not product code. The target is created by `mg_add_oracle_target` with no product compile definitions, forced
includes or product include directories; the program reads only the files named on its command line.

## Divergence

A difference between this oracle and the Python reference, the product or a golden is classified as one of: product
defect, oracle defect, spec ambiguity. Engineering proposes the class with the written definition and the evidence;
research rules. An oracle defect is fixed only under a dated deviation entry, and every leg (goldens, planted rows,
parity) is rerun. No silent golden or oracle edit; no tolerance widening after a failure.

Ruling on the `key.estimate` R2 exception (research second review, r8-oracle-protocol-review-2.md, at 90fe769c0):
accepted on three conditions: (1) no primary claim rests on product-oracle agreement for `key.estimate` alone; (2) this
ruling is recorded here in Divergence; (3) the primary profile tables (Krumhansl 1990, Temperley 2007) are cited here
when read.

Known input-handling differences from the Python reference (outside the fixture contract; none occurs in committed
fixtures): the shared JSON reader refuses `NaN` and `Infinity` literals that Python's json accepts; integers beyond
2^53 lose precision; option abbreviations accepted by argparse (`--prof kk`) are refused; the result is written with
LF line ends on every platform (Python on Windows writes CRLF through text-mode stdout, so parity compares
LF-normalised bytes); for input that is not JSON the exit code (5) and the `validation error: notes: not JSON (` prefix match, but the parser detail in the brackets is worded differently.

## Guard limits

The independence guard sees include names, 8+ digit literals and this file's fields; it cannot see a hand-typed copy of
a short table (the profile values) or an algorithm copied by reading. Both are covered by the "Not read" list above
and research's review.

## Port fidelity (development check, 2026-12-09)

On the 573 committed mg.theory.notes/1 fixtures (`tests/r6/theory/fixtures/dev` 415, `fixtures-v2/dev` 158), each
under definitions 1, 2 and 2 with `--performed` and profiles `kk` and `temperley` (3438 runs), stdout, stderr and the
exit code were byte-identical to the Python reference after LF normalisation. This shows port fidelity, not correctness; the recorded parity
check is MG-1050's. The fixture passages come from the product fixture generator (a known shared input).

## Build and data

Sources `main.cpp`, `pyout.cpp`, `passage.cpp`, `rules.cpp` (plus the shared JSON reader); registration
`Register.cmake`; contract `contract/` (notes, hand expectations, planted expectations, `cases.txt`, manifest) run by
`TheoryContract.cmake` as CTest `oracle.theory_contract`.

## Status

Second review by research (r8-oracle-protocol-review-2.md, at 90fe769c0): PASS, the `key.estimate` R2 exception accepted
on the conditions in Divergence. Open: primary profile table read (Krumhansl 1990, Temperley 2007).
