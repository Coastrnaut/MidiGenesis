# Contract: C20-R1 merge (worker → lead)

On "implemented, awaiting re-review", all of the following hold:

1. Each of the 6 candidates (4 in `scout-repro/C20-R1.json`, 2 in `scout-contra/C20.json` with target C20-R1) is merged
   into `links` or `contrary` (revision 3, `merged_from`, `music_domain`, verification block), or excluded/skipped with
   a screening row giving the reason.
2. Each merged entry: identity resolved (OpenAlex plus Crossref or DataCite), `cache_sha256` equals the sha256 of
   `docs/pdf/<cache_file>`, locator read, finding at most 2 sentences, quotes under 15 words.
3. No merged supporting link concerns a failure source R1 excludes (data, path, nondeterminism, seed/data variance).
4. `argument_note`: at most 4 sentences; names only counted or merged works; concedes nondeterminism, data and
   seed-variance limits; `argument_note_revision` is 2. No `no_direct_search` (3 direct counted).
5. No other reason, claim field or file outside the three lit files and this feature directory changed; JSON parses;
   CSV keeps 7 columns.
6. Report: "counted 3 + merged pending M (links a, contrary b)", excluded and skipped counts.
