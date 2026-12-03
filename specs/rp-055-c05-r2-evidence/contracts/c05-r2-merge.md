# Contract: C05-R2 merge (worker → lead re-review)

Extends `specs/rp-001-evidence-round2/contracts/reason-evidence.md`.

After implement, C05-R2 in `lit/C05.json` satisfies:
1. links = 2 counted + Diff-XYZ (if verified), each merged entry with identity log line, matching sha256, full text,
   read locator, `revision: 3`, `merged_from: "scout-llm"`;
2. Cheng et al. appears once (the published contrary entry, now with its arXiv id);
3. `no_direct_search` has at least 6 queries over at least 2 sources, each mirrored in `search-log-C05.jsonl`;
4. `argument_note` at most 4 sentences, cites only counted or merged entries, concedes anchoring dependence;
5. both candidates have a C05-R2 screening row; if the reason stays at 2 links, the shortfall is stated in `note`.
