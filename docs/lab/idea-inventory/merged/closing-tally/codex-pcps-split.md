# Codex privacy, provider, consent and spend (pcps) split

Owner authorization: Codex 11.7.148. Rows: codex-pcps-split.tsv (PCPS-0001..PCPS-0424). Source pin: review/discovery bde62597ccb0 (the seven source files are byte-identical to c3f5d2041).

| item set | source | total | codex only | joint |
|---|---|---|---|---|
| cap | c-allocation-draft.tsv, CAP features (one row per feature, AC count in reason) | 631 | 96 | 0 |
| r8 | rule8-ids.tsv asks | 3038 | 0 | 243 |
| covered | e5-trace-eng.tsv, class a(...) traced to a passed MG | 683 | 0 | 24 |
| a | e5-trace-eng.tsv, class a(...) traced to a pending MG | 200 | 0 | 9 |
| b_id | e5-trace-eng.tsv, class b:id | 212 | 0 | 14 |
| pending_amend | capability-regroup.tsv, lands_in a pending MG | 455 | 0 | 23 |
| bundled | capability-regroup.tsv, lands_in a CAP and bundled in r8-decisions.tsv | 207 | 0 | 12 |
| pg | capability-regroup.tsv, lands_in a PG or DRAFT group | 285 | 0 | 3 |
| c | e5-c-destinations.tsv | 58 | 0 | 0 |
| total | | | 96 | 328 (424 rows) |

How a row was matched (the reason column names the field or keyword):
- Field: CAP class privacy-provider-consent-spend; label provider-privacy or budget-cost; group tag [privacy/provider/consent/spend].
- Keywords, matched on the ask key (label, action, artifact) when the unit has one: privacy, provider, network/outbound/egress/http/tls/allowlist/redirect, telemetry, consent, spend/billing/usd/pricing/credit balance, cost/paid/price, budget, api key/saved key/provider key/key store, credential/dpapi/secret/password, redact, payload, output/input tokens/token usage/max_tokens, resend/no-send, rate limit/http 429, offline fallback.
- Units with no key are matched on their summary and marked (summary); there a single weak word (provider, payload, resend, offline fallback, network, cost, budget) is not enough.
- False hits removed: a bare "key" (musical key), musical or search budgets (note, density, memory, pan, matched, equal, search budget), "private use" glyphs, verify/time cost, MIDI loopback, numbered list entries like "429".

Overlaps (pcps rows only, by shared unit id; no shared merged-key alias across sets):
- cap and r8: 145 units; cap, bundled and r8: 6; cap and bundled: 6.
- b_id and r8: 14; pending_amend and r8: 17; pg and r8: 3. In all 191 units appear in more than one set.

Text came from eng-crosswalk-keyed.tsv for every unit. Keyword triage is lexical; the joint review reads each row.
