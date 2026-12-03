# Contract: C02-R1 merge (worker → lead)

On "implemented, awaiting re-review", all of the following hold:

1. Each scout-music C02-R1 candidate is either merged into `links` (revision 3, merged_from scout-music, verification
   block) or dropped with a screening row giving the reason.
2. Each merged link: identity resolved (OpenAlex plus Crossref or DataCite), `cache_sha256` equals the sha256 of
   `docs/pdf/<cache_file>`, locator read, finding at most 2 sentences, quotes under 15 words.
3. There is a direct link among counted plus merged links, or `no_direct_search` has at least 6 queries over at least
   2 sources.
4. `argument_note`: at most 4 sentences; it names only counted or merged links; it concedes or answers at least one
   contrary finding.
5. No other reason, claim field or file was changed; JSON parses; CSV has a constant column count.
6. Report: counted / merged / partial / dropped counts.
