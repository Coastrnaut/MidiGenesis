# dd-s42 missing and partly-done ideas

Source: the 12 files of manifests/dd-s42.tsv, each read in full at f91f77541 (receipts.tsv). No result values copied.

## Generating music (what a musician gets)

- R-IDEA-44213 (missing): most offline engines ignore the seed, so "another take" gives the same notes. Variation is a core musician need.
- R-IDEA-44200 (partly done): the discovery lab spends budget on identical candidates. The shortlist skips near-duplicates, but evaluation still counts repeats.
- R-IDEA-44202 (missing): strategies have no idiom tag, so style-targeted searches mix idioms.
- R-IDEA-44219 (missing): no plan uses transition engines, so they never run in normal songs.
- R-IDEA-44220 (missing): FOLLOW HARMONY never appears in LLM plans, and the prompt kit does not teach it.
- R-IDEA-44227 (partly done): per-section fallback replaces a chosen engine. MG-636 announces it, but the user view per section is not confirmed.
- R-IDEA-44256 (missing): plan-limit failures cluster by brief style. Plans need a compact form or a stop rule.
- R-IDEA-44257 (missing): the in-app plan step has one repair turn, while a validator tool loop helped on the bench.
- R-IDEA-44258 (partly done): role answer limit and tool-turn options exist only on reserve builds. MG-1141 covers silent fallback.
- R-IDEA-44261 (partly done): MG-750 fix-its exist but are not used in the plan repair path.
- R-IDEA-44230 (missing): the non-streamed default timeout can cut a charged long answer.
- R-IDEA-44231 (missing): connect cannot use the key ring without --preflight.
- R-IDEA-44265 (partly done): lab promotions do not record whether a person approved them.

## Hearing and analysis

- R-IDEA-44216 (missing): many section boundaries have undefined cadence. The generator should emit phrase ends.
- R-IDEA-44217 (partly done): seam windows have no onset tolerance. Unhumanised scoring avoids the problem only for evidence.

## Export

- R-IDEA-44225 (partly done): an SMF round trip keeps section markers and track names but loses the chord map and declared roles.

## Recovering runs (checkpoints, refusals, records)

- R-IDEA-44232 (missing): a credit-refused cell is stored as finished and never retried.
- R-IDEA-44233 (missing): there is no single-cell rerun, and resume stops at one uncertain request.
- R-IDEA-44208 (partly done): figures quoted in prose rested on a raw file that was lost. A committed per-cell summary is needed.
- R-IDEA-44237 (missing): the corpus loader cannot point at a regenerated corpus.
- R-IDEA-44247 (missing): no zip64 bundles, and no custody route for large bundles.
- R-IDEA-44248 (partly done): step time bounds are hit under load, and no load record is kept.
- R-IDEA-44240 (missing): an automatic OS reboot killed live lanes.

## Evidence and reporting tooling

- R-IDEA-44204 (missing): no inventory identity check (planned = attempted + skipped).
- R-IDEA-44205 (partly done): half-even rounding exists. No threshold-adjacent flag.
- R-IDEA-44245 (missing): two rounding rules conflict (half-even vs half away from zero).
- R-IDEA-44206 (partly done): the per-arm tool-call share is not reported.
- R-IDEA-44209 (partly done): the bench repair policy differs from the product's. There is no product-matching mode.
- R-IDEA-44210 (partly done): the taxonomy has no per-arm split.
- R-IDEA-44234 (missing): billed and booked spend are not separated in the reports.
- R-IDEA-44235 (missing): dry-run refusals give no machine-readable reason codes.
- R-IDEA-44236 (partly done): the non-finite JSON fix exists only on a Round 8 branch.
- R-IDEA-44238 (partly done): run-all starts live sub-runs, including sealed entries.
- R-IDEA-44263 (missing): a synthetic fixture is marked real and not mock.
- R-IDEA-44260 (missing): the driver's END counts were wrong because a shell variable was shared.
- R-IDEA-44264 (partly done): the fixing commit of the P1 field list is still a placeholder.
- R-IDEA-44201 (partly done): lab reports have no hypothesis outcome and no nearest miss.

## Engineering process

- R-IDEA-44251 (missing): no uniform converge record is checked at premerge.
- R-IDEA-44252 (partly done): the arrange-analysis include cycle is left open on the integration line.
- R-IDEA-44254 (partly done): the SQLite and fault oracles still have Python copies.
- R-IDEA-44255 (missing): the batch size for the Round 8 merge is undecided.
- R-IDEA-44249 (missing): hold lines cite no committed rule.
- R-IDEA-44250 (missing): a file sha256 is mislabelled as a blob sha256 in reproduction-rules.md:75.
- R-IDEA-44241 (missing): a stack overflow in the tool-safety fuzz has not been rechecked.
- R-IDEA-44259 (missing): an effort-level probe on plan-limit stops has not been run.
