# Contract: C19-R4 merge (worker → lead)

On "implemented, awaiting re-review", all of the following hold:

1. Each of the 3 candidates in `scout-eval/C19-R4.json` is merged into `links` (or `contrary` if its finding is a
   monotonic positive relation) or dropped with a screening row giving the reason.
2. Each merged entry: identity resolved (OpenAlex plus Crossref), `cache_sha256` equals the sha256 of
   `docs/pdf/<cache_file>`, locator read, statistics match, finding at most 2 sentences.
3. Directness follows the C19 rule with modality recorded; counted links' labels unchanged.
4. `argument_note`: at most 4 sentences; names only counted or merged works; concedes the non-monotonic relation;
   states the proxy and novelty-meaning limits; contains no "no counterevidence" claim; `argument_note_revision` 4.
5. No other reason, claim field or file outside the three lit files and this feature directory changed; JSON parses;
   CSV keeps 7 columns.
6. Report: "counted 3 + merged pending M", dropped count, the `gaps` update needed and the ledger baseline mismatch.
