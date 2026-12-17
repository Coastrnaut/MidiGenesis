# Contract: supplied comparison protocol (MG-3625)

Entry points (unchanged): `midigenesis experiment <plan.json> --workspace <dir>` and the review stdio `experiment` call.

| Surface | Contract |
|---|---|
| Plan keys | allowed: schema, reference, choices, question, budget, objective, original, track, title, goal_only, morph_batches, minimum_gain, groups (plus card and guards from MG-3626, audibility and keymap from MG-3627/decision 140); others refused ("expected mg.experiment/1") |
| `when` | verified true runs; verified false skips with "<dep> did not satisfy <predicate>"; pending/failed/invalid prior keeps the row pending with "unresolved: <dep> is <state>" |
| Controls | invalid control: stop "invalid required control"; pending control: stop "required control unresolved"; no recommendation in both |
| `groups` | validated as in data-model.md; a non-list or more than 64 refused "groups must be a list of at most 64"; malformed groups refused with "each group needs a unique id, a primary and members" or "group members must be supplied choices other than the primary" |
| `ten_a` | present on eligible rows when `original` is bound; reasons "the two records name different final pairs", "fails against parent", "fails against original" |
| Inputs | a binding whose hash differs is refused "missing, stale or oversized input: <name>" |
| Eligibility | a lost or gained known metric is never eligible |

Documented for users in docs/cli/README.md (experiment section). Test: CTest `core.experiment_contract`.
