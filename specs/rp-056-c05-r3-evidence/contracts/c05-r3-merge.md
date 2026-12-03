# Contract: C05-R3 merge (worker → lead re-review)

Extends `specs/rp-001-evidence-round2/contracts/reason-evidence.md`.

After implement, C05-R3 in `lit/C05.json` satisfies:
1. links = 3 counted + Ferdowsi et al. (if verified); contrary = Kamoi Sec 5.1 + EvalGen + tau-bench (if verified);
2. every merged entry: identity log line, matching sha256, full text, read locator, `revision: 3`, `merged_from`;
3. no duplicate work keys within links or within contrary;
4. `no_direct_search` >= 6 queries over >= 2 sources, mirrored in the search log;
5. `argument_note` at most 4 sentences, names EvalGen (or a stronger contrary) and concedes the tau-bench scope;
6. 4 screening rows for C05-R3.
