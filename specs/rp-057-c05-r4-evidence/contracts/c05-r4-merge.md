# Contract: C05-R4 merge (worker → lead re-review)

Extends `specs/rp-001-evidence-round2/contracts/reason-evidence.md`.

After implement, C05-R4 in `lit/C05.json` satisfies:
1. links = 3 counted + Cococo + AI Chains (each only if verified), at most 5;
2. contrary = Who&When + AGDebugger (if verified);
3. every merged entry: identity log line, matching sha256, full text, read locator, `revision: 3`,
   `merged_from: "scout-hci"`; directness per umbrella definition with corrections logged;
4. at least one direct music link, or `no_direct_search` (>= 6 queries, >= 2 sources);
5. `argument_note` at most 4 sentences, concedes step-attribution unreliability;
6. 4 screening rows for C05-R4.
