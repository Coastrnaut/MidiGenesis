# Contract: C10-R3 merge (worker → lead)

On "implemented, awaiting re-review", all of the following hold:

1. Each of the 5 scout-sys candidates for C10-R3 is either merged (revision 3, merged_from scout-sys, music_domain,
   verification block) into `links` (Silent Egress, AgentDojo, IsolateGPT) or `contrary` (EchoLeak, arXiv 2611.10395,
   with bearing), or dropped with a screening row giving the reason.
2. Each merged entry: identity resolved (OpenAlex plus Crossref, or the arXiv record) with corrections logged
   (AgentDojo authors), `cache_sha256` equals the sha256 of `docs/pdf/<cache_file>`, locator read, finding at most 2
   sentences, quotes under 15 words, mechanism class stated in `context`.
3. A direct link among counted plus merged links exists (Progent counted); no `no_direct_search` is added.
4. `argument_note`: at most 4 sentences; names only counted or merged works; distinguishes tool-call policies from
   destination allowlists; reports Silent Egress as a single-model ablation with its bypass caveats; concedes the
   EchoLeak relay bypass and allowed-flow manipulation.
5. No other reason, claim field or file changed; JSON parses; CSV has a constant column count.
6. Report: counted / merged links / merged contrary / dropped counts.
