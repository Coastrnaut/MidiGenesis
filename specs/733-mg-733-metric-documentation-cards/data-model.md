# Data model: Metric documentation cards (MG-733)

## Card (`midigenesis.r6.metric_card.v1`, fields added)

| field | type | notes |
|---|---|---|
| schema, id, family, kind, card, relations | as MG-730 | unchanged |
| definition | object | formula, units, scope, direction, unknown_when, source (registry text verbatim) |
| results | object | relations, known_groups, monotonicity, redundancy |

`results.relations`: object, one key per relation key in order (9): `{verdict, citation?}`; verdict in
{holds, fails, untested}.

`results.known_groups`, `results.monotonicity`: `{verdict, estimate?, interval?, citation?}`; verdict in
{supported, not_supported, undetermined, untested}; interval `[lo, hi]` numbers with lo <= hi.

`results.redundancy`: `{verdict: "untested"}` or `{verdict: "reported", cluster, partners: [{metric, rho}], citation}`;
partners name registered metrics other than the card's, rho in [-1, 1].

Citation: `{file, sha256, entry_hash}`; a field without a citation has verdict `untested` and no other keys.

## Result file (`midigenesis.r6.metric_card_results.v1`)

| field | rule |
|---|---|
| schema | exactly `midigenesis.r6.metric_card_results.v1` |
| entry | non-empty string (e.g. `E41`) |
| entry_hash | 64 lowercase hex, required |
| metrics | array; each `{metric, relations?, known_groups?, monotonicity?, redundancy?}`; metric registered, once per file |

Merging several files: one source per (metric, field); for relations the field is (metric, relation).
Any rule broken: the whole command is refused (exit 5), no card printed, nothing written.

## Pages

`<id>.md` per metric and `index.md` (table: id, family, evidence status, relations holding/failing/untested,
known groups, monotonicity, redundancy).
