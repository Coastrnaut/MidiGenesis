# Contract: C10-R1 merge (worker → lead)

On "implemented, awaiting re-review", all of the following hold:

1. Each of the 5 scout candidates for C10-R1 (4 in `scout-sys/C10-R1.json`, 1 in `scout-contra/C10.json`) is either
   merged (revision 3, merged_from, music_domain, verification block) into `links` (verdict supports) or `contrary`
   (verdict contrary, with bearing), or dropped with a screening row giving the reason.
2. Each merged entry: identity resolved (OpenAlex plus Crossref, or the arXiv record), `cache_sha256` equals the sha256
   of `docs/pdf/<cache_file>`, locator read, finding at most 2 sentences, quotes under 15 words.
3. A direct link among counted plus merged links exists (PAPILLON counted); no `no_direct_search` is added.
4. `argument_note`: at most 4 sentences; names only counted or merged works; concedes the local-serving exposure
   finding (with its loopback qualifier) and the quality cost; cites no by-construction result as a measurement.
5. No other reason, claim field or file was changed; JSON parses; CSV has a constant column count.
6. Report: counted / merged links / merged contrary / dropped counts.
