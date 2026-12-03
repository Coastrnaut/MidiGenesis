# Contract: C19-R1 merge (worker → lead)

On "implemented, awaiting re-review", all of the following hold:

1. Each of the 2 scout candidates in `scout-eval/C19-R1.json` is either merged into `links` (revision 3,
   `merged_from: "scout-eval"`, `music_domain`, verification block) or dropped with a screening row giving the reason.
2. Each merged entry: identity resolved (OpenAlex plus Crossref, or the arXiv record), `cache_sha256` equals the sha256
   of `docs/pdf/<cache_file>`, locator read, finding at most 2 sentences, quotes under 15 words; a framework paper is
   worded as an argument and labelled indirect.
3. Either a counted or merged link is measured on music, or C19-R1 carries a one-line `no_direct_search` and
   `search-log-C19.jsonl` holds at least 6 new RP-110 queries over at least 2 sources.
4. `argument_note`: at most 4 sentences; names only counted or merged works (Foscarin et al. only as the limit);
   concedes that the evidence is non-music or unmeasured and that after-the-fact reconstruction fails on malformed
   records; `argument_note_revision` is 4.
5. No other reason, claim field or file outside the three lit files and this feature directory changed; JSON parses;
   CSV keeps 7 columns.
6. Report: "counted 2 + merged pending M", dropped count, and whether the target of 3 is met.
