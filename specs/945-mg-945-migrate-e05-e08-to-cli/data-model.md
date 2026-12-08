# Data model: E05 and E08 migration (MG-945)

Shared entities (recorded input, steps file, constants description, overrides block, equivalence report) are as in
specs/930-mg-930-migrate-e02-to-cli/data-model.md.

## E05

- **Class**: name, label (invalid, valid), rule; order fixed (12 invalid then 6 valid); index k drives the seed.
- **Item**: id `<class>-NN`, class, label, song (first applicable from (i + step) mod 24), seed (20261203 + 1000 (k + 1)
  + i, unshifted), sha256 of the UTF-8 text, file; after the calls lint (passed / rejected / internal / excluded),
  lint_code, visible (true / false / null; only invalid items with a completed lint call).
  Validation: a class with no applicable song is a run technical failure.
- **Class row**: class, label, items, passed, internal, excluded, k (wrong decisions), n (observed), rate (6 places),
  wilson (6 places), error (`false_pass` or `false_reject`).
- **Patch row**: k, n, rate, wilson, invisible ids.
- **Primary**: k false passes over n observed invalid items, estimate, Wilson interval, p_less, p0 0.05, support_raw,
  mde, false passes; outcome order not_estimable, support, contrary, null.

## E08

- **History script**: seed, song (ALL_SONGS[h mod 24]), steps [(op, song)] (merge becomes commit without a prior draft
  commit), stop_at (1..4), frac in [0, 1); calibration adds `other` and uses the fixed steps branch_commit, merge,
  commit(other), branch_commit.
- **History state** (step list): main head, draft head, accepted list; transitions: import -> info (accept) ->
  [branch create] -> step (accept on exit 0 with a revision, else `refused exit N`) ... -> stop -> recovery.
- **Recovery record**: reopen_s (or null), tries, lost [{revision, reason: `never reopened (<code>)`, `unreadable exit
  N`, `hash changed`}], state consistent / detected / undetected (null on a missed kill).
- **History row**: id, seed, song, steps [{op, song, result, duration_s}], stop {step, op, moment_s, killed},
  recovery, accepted [{op, revision, content_hash, score_hash}], or `excluded` reason.
- **Clock reading list**: floats in reading order; durations and reopen times are differences of readings.
- **Primary**: k histories with a loss over n observed (n <= 1000), loss_count, Wilson interval, p_less, p0 0.01, mde,
  rule_of_three upper when k = 0, lost list; outcome support / contrary / null.
