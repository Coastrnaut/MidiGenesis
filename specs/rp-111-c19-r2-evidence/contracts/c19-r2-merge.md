# Contract: C19-R2 merge (worker → lead)

On "implemented, awaiting re-review", all of the following hold:

1. Each of the 3 candidates (1 in `scout-eval/C19-R2-offscope.json`, 2 in `scout-contra/C19.json`) is merged into
   `links` (supports) or `contrary` (with bearing), or dropped with a screening row giving the reason.
2. Each merged entry: identity resolved (OpenAlex plus Crossref or DataCite, or the preprint record), `cache_sha256`
   equals the sha256 of `docs/pdf/<cache_file>`, locator read, finding at most 2 sentences, numbers match the text.
3. Directness follows the C19 rule with modality recorded; relabels logged; contrary entries do not raise the direct
   count; counted links' labels unchanged.
4. `argument_note`: at most 4 sentences; names only counted or merged works; concedes bounded similarity validity and
   the audio-to-symbolic gap; keeps "possible overlap, not proof"; `argument_note_revision` 4.
5. No other reason, claim field or file outside the three lit files and this feature directory changed; JSON parses;
   CSV keeps 7 columns.
6. Report: "counted 3 + merged pending M" links, merged contrary count, dropped count.
