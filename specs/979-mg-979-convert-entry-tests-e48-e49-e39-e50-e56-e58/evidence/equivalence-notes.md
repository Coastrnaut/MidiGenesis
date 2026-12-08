# MG-979 equivalence notes

Lines are those of the tree at cac9854ca (merge-base of feat/mg-979-982-close) unless a revision is named. "Old" means
the old analysis at 92e93de18 (`git show 92e93de18:scripts/experiments/eNN/analysis.py`), the old side of the mutation
run.

## E49 SEED0 and the registered seed lists

**SEED0.** 20261203, a fixed (not overridable) constant: tools/evidence/entries/e49.cpp:78
(`{"SEED0", 20261203, false}`); old e49 analysis.py:21 (`SEED0 = 20261203`). The other seed-relevant constants:
TARGET 20000 (e49.cpp:77, overridable), MAX_CASES_PER_CALL 5000 (79, overridable), MAX_CALLS 2000 (80, fixed).

**Derived call seeds.** The step list scripts/experiments/e49/analysis.py makes every fuzz call with seed SEED0 + k:
- grammar and uniform arms (`successive`, 41-51): k = 0, 1, ... while the replies' `cases` total stays below TARGET and
  k < MAX_CALLS; old analysis.py:91-92 is the same loop;
- bytes arm (`bytes_arm`, 54-61): per seed document, k restarts at 0 and advances only when one document needs more
  than MAX_CASES_PER_CALL cases; old analysis.py:108.

With the registered constants and full replies, grammar and uniform each make 4 calls (seeds 20261203..20261206), and
the bytes arm gives each of the 28 seed documents (24 R6-004 songs plus 4 stored Round 5 MGL files,
tests/r6/e49/test_e49.cpp:28) 20000 // 28 = 714 or 715 cases, below 5000, so one call each with seed 20261203. If
replies return fewer cases than requested, the arms run on up to SEED0 + 1999 = 20263202.

**Registered seed lists found.**
- tests/fixtures/r6/manifest.json:13-24 `run_seeds` 20261203..20261212 (ten values); also `seed_family` 20261203 (12),
  `bootstrap_seed` 20261203 (25) and `draw.seed` 20261203 (28).
- tests/fixtures/r6/main/planted-transform-seeds.json:5 (listed in the fixture manifest, 428): seed = 20261203 +
  1000 * (transform index + 1) + song number, i.e. 20262204..20268227.
- scripts/experiments/frozen.json has no seed list.

**Overlap of the derivation.** Yes. Every registered-mode fuzz seed (20261203..20261206, and 20261203 for every bytes
call) is on `run_seeds`, and SEED0 equals `seed_family`, `bootstrap_seed` and `draw.seed`. The theoretical range up to
20263202 also reaches all ten `run_seeds` and the first block of planted-transform seeds (20262204..20262227,
transform `transpose`), though only after more than 1000 short replies in one arm. This is structural (SEED0 is not
overridable and the registered analysis must keep it) and is reported to the lead, not fixed here (Clarifications Q3).

**Committed fixtures.** tests/r6/e49/recorded/manifest.json lists 332 files, every one class P (origin
tests/evidence/entries/m4/equiv_m4.py, the old simulated studio as the step list recorded it). No row has a
`capture_seed` field (the rows carry only path, sha256, class, origin), and `git grep capture_seed` finds the word
only in the check tests/r6/e49/test_e49.cpp:45. So no committed fixture is a capture from a real studio, and zero
committed capture seeds fall on any registered list (SC-006 holds).

The recorded argv and replies do carry seeds: the six recorded call listings (blobs 1a392aef6f99f5f7.jsonl,
1f04ac5cb846cf34.jsonl, 224fd3bd5bf92db7.jsonl, 73a4f8965efc008b.jsonl, aad03ef9fb8d2f7c.jsonl, f821036535a8ace2.jsonl,
used by cases bytes-crash, bytes-timeout, roundtrip-not-loadable, clean, reduced-300, short-arm) contain 200 distinct
`--seed` values 20261203..20261402 (the simulated replies are small, so the arms make many calls), and the reply
`seed` fields repeat them. All ten `run_seeds` values appear (20261203 128 times, 20261204 and 20261205 11 times each,
20261206..20261212 9 times each). These are the analysis's own argv seeds on simulated content, which the ruling
permits (P fixtures reuse content under the analysis's argv seeds); none reaches the planted-transform range (largest
20261402 < 20262204).

**Gaps for the slot agent (not fixed here).**
1. There is no real-shaped E49 fuzz, roundtrip or catalog fixture: no class D/S file exists, so the clarification's
   "real-shaped fuzz fixtures are captured by direct studio calls with off-list seeds" and FR-003 (condition 9, one
   real-shaped fixture per studio call kind) are not yet met for E49. tests/r6/r7/recorded-fixtures.json, which FR-003
   names for regeneration commands, does not exist at cac9854ca.
2. E49-S01 (test_e49.cpp:36-53) passes vacuously: it refuses only rows that carry a `capture_seed` on `run_seeds`, so
   an on-list capture recorded without the field would not be caught. When real-shaped fixtures are added, each row
   should carry its `capture_seed` (and the check should also require the field on every non-P row and refuse the
   planted-transform seeds).

**Follow-up 2026-12-08 (T039).** One real-shaped E49 fixture is committed: tests/r6/e49/fixtures/recorded/real-1/call-0001.json,
the `--json` stdout of `midigenesis_ws studio mgl fuzz --mode grammar --cases 10 --seed 30261203 --json` (exit 0, outcome
clean, 20 cases, 0 findings) from the slot Release build copied to a scratch folder. Class S (grammar mode generates its
documents; no song or registered input read). Capture seed 30261203 = SEED0 + SEED_SHIFT 10000000 (D16), off run_seeds,
seed_family, bootstrap_seed, draw.seed and the planted-transform range. Listed in tests/r6/e49/fixtures/MANIFEST.json
(`capture_seed` "30261203", origin registry:e49-fuzz-grammar-30261203) and in tests/r6/r7/recorded-fixtures.json with
its regeneration command (volatile none). The class-P manifest tests/r6/e49/recorded/manifest.json is unchanged, so
E49-S01 (which reads only that manifest and requires class P) is unaffected; the new MANIFEST.json row satisfies the
capture-seed rule E49-S01 states. Still open: real-shaped captures of the uniform, bytes, roundtrip and catalog call kinds
(condition 9 per call kind), a check that reads the new MANIFEST.json, and the pins-manifest rows for the two new files
(the lead's `cmake -DCLASS=pins` sweep classifies them by the existing rules tests/r6/*/fixtures/MANIFEST.json and
tests/r6/*/recorded/*).

## E50 McNemar overflow

**Old implementation.** The old E50 analysis called `stats.mcnemar_exact(b, c)` (two-sided) for each secondary pair
(old e50 analysis.py:151). scripts/experiments/stats.py:72-83 `mcnemar_exact`: n = b + c; 1.0 for n = 0; otherwise
`sum(math.comb(n, i) for i in range(0, min(b, c) + 1)) / 2 ** n` and `min(1.0, 2 * tail)` (greater/less tails at
79, 81). Every term is an exact Python integer; the only float step is the int / int true division.

**New implementation.** tools/evidence/entries/e50.cpp:626-638 (`mcnemar`, called for C vs B, D vs C, B vs A at
769-771) counts b and c and calls `xs::mcnemarExact(b, c)` in process (src/analysis/experiment_stats_proportion.cpp:142-162):
exact `PyInt` binomial sums (`tailSum`, `PyInt::comb`, `mulSmall`/`divSmall`), `PyInt::pow2(n)`, then
`PyInt::trueDivide` (src/analysis/experiment_stats_int.cpp:209-235), CPython's long_true_divide statement by
statement. trueDivide throws `std::overflow_error` only when the quotient's binary exponent E exceeds 1024 (231) or
rounds to infinity (234); a quotient below the smallest subnormal returns 0.0 (`roundToDouble`, 175-188, `keep < 0`).
E50 does not go through `studio stats` (its `studio.stats.oracle_error` mapping, src/cli/studio_stats.cpp:363, is not
on E50's path).

**Bound on E50's inputs.** Each item adds to at most one of b and c (the two conditions in e50.cpp:632-633 exclude each
other), so n = b + c is at most the number of items. Items per code are the registry example plus its body re-seeded
into every song of SONGS (`candidates`, e50.cpp:313-329; SONGS tests/fixtures/r6/main/songs, 82, holds 24 .mgl files),
so at most 25. MAX_CODES is null in registered mode (e50.cpp:78, every reachable code) and the diagnostic registry
holds 219 codes (docs/mgl/grammar/diagnostics.json:2118 `"count": 219`; E50 keeps only the error-severity codes, so
fewer). Hence n <= 219 x 25 = 5475 on any natural input; MIN_CODES 25 (77) is only a lower bound.

**Why no overflow.** The tail sum is at most 2^n (for the two-sided tail, at most 2^(n-1)), so the quotient is at most
1 and its exponent E is at most 1, far below 1024; the old Python division raises OverflowError under the same rule
(quotient too large for a float), which a quotient <= 1 never meets. The result needs no factorial or float
intermediate: `math.comb` and `PyInt` are exact at any size (n = 5475 gives integers of about 5,500 bits). The smallest
tail, 1 / 2^n, underflows to 0.0 once n exceeds about 1074 in both implementations, without an exception, and
`2 * tail` stays <= 2 before `min(1.0, ...)`. So neither side can overflow for any n, not only for n <= 5475; the
only condition that would change the C++ result is n >= 2^32, where `u32(n)` wraps (a wrong value, not an overflow),
which is unreachable (n <= 5475). This confirms the annex note "McNemar (151, no natural overflow)" and the Edge Cases
statement; the planted raise of condition 5 therefore uses the reserved test override `__raise`
(tools/evidence/entries/entry.h:162-166; E50-R01 in the map plants ZeroDivisionError), never a natural input.

## Declared condition-10 differences (T041, from amendments/001.md rows 54 and 67)

- **E50 pointer edits.** `mgl::fixesToJson` (src/mgl/fixits.cpp:471) omits `start`/`end`/`replacement` for a pointer
  edit (479; `pointer`/`value` at 480-481), which `replaceWord` makes only for a JSON-form plan (fixits.cpp:107, 136).
  On such a plan the new side exits 5 (tools/evidence/entries/e50.cpp:358-362, `need`); the old side raised KeyError
  (92e93de18 e50 analysis.py:66). Both refuse; only the failure form differs (a typed exit 5 against an uncaught
  exception). E50's items are text-form plan examples, so neither path is reached on the registered inputs. Declared,
  not equivalence-tested.
- **E39 raw `failure_value`.** Read (stats.py:1297, 1338; src/analysis/experiment_stats_multiverse.cpp:282, 571;
  tools/evidence/entries/e39.cpp:215) but written by no raw-table writer, so on real output the key is always absent
  and both sides take the old default (old analysis line 106). It appears only in planted tables, where both sides
  read the same value. Declared; no estimate depends on it.

## Residual Python (T026, amendments/003.md)

- E48: no residual file. The retained `load_stored` source is pinned by sha256 in C++ (E48-LS1); FACT_MAP and
  STORED_DIR through `entry describe` (E48-D01, E48-D02). Lead decision 2026-12-08 (reversible).
