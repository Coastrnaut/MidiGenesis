# Contract: review-serve "review.*" ops (MG-3699)

Transport, answer forms and error translation follow MG-3696's
[review-serve-rows](../../3696-mg-3696-experiment-script-thinning/contracts/review-serve-rows.md), with one more
raised kind, ZeroDivisionError.

| Op | Arguments | Answer text |
|----|-----------|-------------|
| review.match_cost | removed, added, tolerance | cost block (changed, added, removed, ambiguous_matches, fields) |
| review.scope_cost | change | cost block |
| review.expanded_cost | changes | changed, added, removed, ambiguous_matches, fields, total, lanes_touched |
| review.compare | baseline, reference, scores, metrics | delta, metric_delta, status, comparable, coverage_changes |
| review.check_patch | added, profile | {patch_check, refusal (string or null)} |
| review.near_ties | rows (scores only), ranking, tolerance | list of ties |
| review.omissions | items | list of trials |
| review.name_overlap | message, edit, lane, section, scope | message string |
| review.lead_selection | op, scope, line, lead | sorted target indices |
| review.observations | scopes (event fields read), link_roles | findings by measure |
| review.grid_diagnostics | name, candidates, metres, length, tolerance | diagnostics dict or {} |
| review.choose_profiles | controls (key list), strategy, focus, pins, count, dynamics | chosen list |
| review.match | entries (manual_review, available, evidence), evidence | sorted group ids |
| rows.edit_fields | result (evidence, semitones) | sorted field names |

The wrappers rebuild the old return values as described in research D2-D4.
