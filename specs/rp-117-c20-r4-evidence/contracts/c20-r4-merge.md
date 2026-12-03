# Contract: C20-R4 merge (worker → lead)

On "implemented, awaiting re-review", all of the following hold:

1. Each of the 4 candidates in `scout-repro/C20-R4.json` is merged into `links` (revision 3, `merged_from:
   "scout-repro"`, `music_domain: true`, verification block) or dropped with a screening row giving the reason.
2. Each merged entry: identity resolved (OpenAlex plus Crossref), `cache_sha256` equals the sha256 of
   `docs/pdf/<cache_file>`, locator read, finding at most 2 sentences, quotes under 15 words, eligibility recorded.
3. No merged entry is labelled direct unless its locator reports a test (replication, re-run, audit); the corpus
   paper's relabel is logged.
4. `argument_note`: at most 4 sentences; counted or merged works only; keeps Raff's code-release concession; concedes
   that trails make derivation inspectable without guaranteeing equal results; `argument_note_revision` 3.
5. No other reason, claim field or file outside the three lit files and this directory changed; JSON parses; CSV keeps
   7 columns.
6. Report: "counted 3 + merged pending M", music-domain links, dropped count, stale ledger baseline.
