# Quickstart checks: Local Qwen and formats (RP-219)

P = `docs/lab/research-review-audit/after-t6/rp-219-local-qwen-formats.md`.

1. `grep -c "^| Q[1-4] " P` gives 4 (cells); the format table lists MGL, ABC, JSON with an admission rule each.
2. P declares exactly two contrasts (C-FMT, C-ENV) and their summaries; no other comparison is declared.
3. The prompt table has 12 id slots and seeds 11, 12; the exclusion line names holdout, E63, R6-141 held-out and the
   400 USD study briefs.
4. The Report has the protocol-sha slot, four log-hash slots, "USD: {n}" and "non-loopback calls: {n}", and 0 rows.
5. No number from a run appears in P.
