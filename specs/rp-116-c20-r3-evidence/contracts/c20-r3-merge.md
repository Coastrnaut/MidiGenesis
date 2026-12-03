# Contract: C20-R3 merge (worker → lead)

On "implemented, awaiting re-review", all of the following hold:

1. The candidate in `scout-repro/C20-R3.json` is merged into `links` (revision 3, `merged_from: "scout-repro"`,
   `music_domain: true`, verification block) or dropped with a screening row giving the reason.
2. A merged entry: identity resolved (OpenAlex; published twin checked), `cache_sha256` equals the sha256 of
   `docs/pdf/<cache_file>`, locator read, finding at most 2 sentences with numbers matching the text, entailment
   naming the hypothesis removed, preprint status stated if applicable.
3. `search-log-C20.jsonl` holds at least 6 RP-116 contrary queries over at least 2 sources, or the note no longer says
   that no contrary study was found; any verified contrary work is in `contrary` with `merged_from: "rp-116-search"`.
4. `argument_note`: at most 4 sentences; counted or merged works only; concedes publication bias and benchmark-bound
   scope; `argument_note_revision` 2.
5. No other reason, claim field or file outside the three lit files and this directory changed; JSON parses; CSV keeps
   7 columns.
6. Report: "counted 3 + merged pending M", music-domain links, contrary search result.
