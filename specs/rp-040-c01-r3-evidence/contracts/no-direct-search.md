# Contract: no-direct search trail

A reason may close without a direct link only when its record in `lit/C##.json` has a `no_direct_search` object with:
1. at least 6 queries, each also present as a line in `lit/search-log-C##.jsonl`;
2. at least 2 distinct sources (for example OpenAlex and Crossref);
3. coverage of synonyms, older and 2023-2026 work, and at least one chaining step;
4. a conclusion ("none found") and the date.

For C01-R3 the queries are run in every outcome (spec FR-011); the object is written only if no direct link survives
verification.
