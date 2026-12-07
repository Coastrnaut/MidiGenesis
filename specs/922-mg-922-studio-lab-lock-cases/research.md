# Research: MG-922

## R1 CPython random.Random compatibility
- Decision: port CPython 3.12 `_randommodule.c` and `random.py` paths used by make_cases: seed(str) version 2
  (`int.from_bytes(s.encode() + sha512(s.encode()).digest(), "big")`), init_by_array over the 32-bit words least
  significant first, genrand_uint32, getrandbits(k) (k <= 32 one word, larger k word by word, low words first),
  `_randbelow_with_getrandbits` (k = n.bit_length(), reject r >= n), randrange(start, stop) = start + _randbelow(width),
  shuffle (i from n-1 down to 1, j = _randbelow(i+1)).
- Rationale: the frozen cases.json files were written by these calls; any other generator changes the case set and
  makes E06/E60 not_estimable.
- Alternatives: committing cases.json only and reading it (rejected: the round plan requires the command to replace
  make_cases, and the experiments' check `frozen != make_cases()` needs a generator); std::mt19937 (rejected: different
  seeding).
- Evidence: CPython vectors in core.r7_lock_cases; both case sets equal their cases.json.

## R2 cases_sha256
- Decision: sha256 of the canonical compact dump (sorted keys, no whitespace, shortest round-trip numbers).
- Rationale: the studio's canonical JSON; equals `json.dumps(cases, sort_keys=True, separators=(",", ":"))` for these
  ASCII documents (checked in the equivalence log).

## R3 E29 trace definitions
- Decision: follow e29 exactly: note_share over brief.key and chord_fit.* checks (null with none), objective
  (satisfied_hard default 0, -failed_distance default 0.0) compared lexicographically, best-so-far over the first
  `budget` evaluations padded with the last best, share = note_share or 0.0, auc = stats.mean (plain left-to-right sum
  over n), first_full = first index with share 1.0, stop rule D, plan_ok = all of brief.tempo/metre/length/sections
  satisfied (all of none is true).
- Rationale: MG-933 migrates E29 onto these values and must reproduce its results.

## R4 Census and labels
- Decision: `--census-runs` names other runs of the same brief; census = distinct shares over every evaluation of all
  named runs (E29 `values` per brief), seed_sensitive when more than one; label of each other run against this run by
  revision-sequence equality (E29 `failed_constraint_cases` label).
- Rationale: these are the E29 pre-run row's by_construction labels and census inputs, reported by the command; E29's
  k is the count of seed-sensitive briefs, a sum the step list does.
