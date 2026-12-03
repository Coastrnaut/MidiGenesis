# Contract: C10-R2 merge (worker → lead)

On "implemented, awaiting re-review", all of the following hold:

1. Each of the 4 scout-sys candidates for C10-R2 is either merged (revision 3, merged_from scout-sys, music_domain,
   verification block) into `links` (verdict supports) or `contrary` (LLM-Redactor, with bearing), or dropped with a
   screening row giving the reason.
2. Each merged entry: identity resolved (OpenAlex plus Crossref, or the arXiv record), `cache_sha256` equals the sha256
   of `docs/pdf/<cache_file>`, locator read, finding at most 2 sentences, quotes under 15 words.
3. A direct link among counted plus merged links exists (Ngong counted); no `no_direct_search` is added.
4. `argument_note`: at most 4 sentences; names only counted or merged works; keeps the LLM-judged caveat on Ngong;
   concedes residual leakage after minimization and the utility cost.
5. `revised_text` unchanged (or the change logged in `wording_log`); no other reason, claim field or file changed;
   JSON parses; CSV has a constant column count.
6. Report: counted / merged links / merged contrary / dropped counts.
