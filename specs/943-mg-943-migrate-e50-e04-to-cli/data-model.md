# Data model: E50 and E04 migration (MG-943)

| Entity | Fields | Rules |
|---|---|---|
| E50 code | code, severity "error", stage | registry from `mgl diagnostics --list`, sorted by code; MAX_CODES caps reachable codes |
| E50 item | id (file stem), code, stage, origin (example or song stem), file (shortened), sha256, fixes, fixed_sha256, mined | kept when the first error equals the seeded code; fixed_sha256 only when exactly one fix |
| E50 attempt | (item, arm) -> success (errors_after == 0), outcome, worse (outcome "worse"), same_as_fix | arms A code, B locator, C hint, D fix |
| E50 per-code row | code, stage, mined, items, A..D success rates, c_minus_b | written to per-code.json |
| E50 raw row | unit = code, reference B, value C - B or null with status technical_failure | raw.json mg.multiverse.raw/1 |
| E04 case | id `<song>-<transform>-L<level>`, song, transform, level, seed, targets, motif/development/screen | 24 x 7 x 4 = 672 when unbounded |
| E04 negative | id `<source>-<song>-<transform>`, source a/b/c, motif_song, transform, against, related | a: song ((s + t) mod 24) + 1; b: genre (7s + t) mod 5; c: MG-286 plan (7s + t) mod n |
| E04 plan.json | cases and negatives as above with folders and files | written by the plan stage |
| Folds | calibration / test, rule `random.Random(20261203).shuffle` | first 12 calibration |
