# Contract: C10-R4 merge (worker → lead)

On "implemented, awaiting re-review", all of the following hold:

1. Each of the 3 scout-sys candidates for C10-R4 is either merged (revision 3, merged_from scout-sys, music_domain,
   verification block, clause tag) into `links`, moved to `contrary` with a bearing and a logged reason, or dropped
   with a screening row giving the reason.
2. Each merged entry: identity resolved (OpenAlex plus Crossref, ACL Anthology, or the arXiv record), `cache_sha256`
   equals the sha256 of `docs/pdf/<cache_file>`, locator read, finding at most 2 sentences, quotes under 15 words.
3. A direct link among counted plus merged links exists (Tran et al. counted); no `no_direct_search` is added.
4. `argument_note`: at most 4 sentences; names only counted or merged works, each for its clause; keeps the Presidio
   and self-report caveats; concedes the untested opt-in local store, the agent-memory transfer limit and that
   retention does not limit what users send.
5. `revised_text` unchanged (or the change logged); no other reason, claim field or file changed; JSON parses; CSV has
   a constant column count.
6. Report: counted / merged links / moved to contrary / dropped counts.
