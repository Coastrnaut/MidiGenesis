# Contract: `mg_evidence review-serve` rows ops (MG-3696)

One request per line, one reply per line, on the same process as the sha256 and canon ops.

| Request | Reply `text` (JSON, old insertion order) |
|---------|------------------------------------------|
| {"op":"rows.routes","choices":[...]} | [index, ...] sorted by (round, id) |
| {"op":"rows.observed","row":R} | [flag, ...] |
| {"op":"rows.conditions","when":[[dep,pred],...],"rows":{id:R}} | [[why...],[unresolved...]] |
| {"op":"rows.choose","rows":[R...],"top":N} | [[ranking ids],[chosen ids]] |
| {"op":"rows.account","rows":[R...]} | {completed, failed, skipped, pending, requested, aliases, ...} |
| {"op":"rows.check_groups","groups":[...],"ids":[...]} | null |
| {"op":"rows.group_results","groups":[...],"rows":{id:R}} | [{id, primary, state, strict, delta, members, qualified, unresolved_required, attribution}] |
| {"op":"rows.record","row":R,"base":B\|null,"floor":F} | {parent, final, delta, checks, strict} |
| {"op":"rows.link_records","vs_original":A,"vs_step":B} | {"reasons":[...],"pass":bool} |
| {"op":"rows.key_status","scores":S} / "rows.term_values" / "rows.term_points" | value / {metric: value} |
| {"op":"rows.bundle_fields","bundle":[...]} | [field, ...] |

What the old helper raised comes back as an answer, not a protocol error:
- {"raises":"ValueError","message":M} for a failed require, with the old message;
- {"raises":"KeyError","key":K} for a missing subscript;
- {"raises":"TypeError","message":M} for a str concatenation with a non-str, or arithmetic on a non-number.

The experiment.py wrapper raises it. A malformed request or an unknown op stays a protocol error,
{"error":REASON,"kind":"value"}, which review_evidence._ask raises as ValueError. review_evidence.py is not changed:
accept.rule_hashes records its sha256 in every result.json.
