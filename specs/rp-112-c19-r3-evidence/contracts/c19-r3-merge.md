# Contract: C19-R3 merge (worker → lead)

On "implemented, awaiting re-review", all of the following hold:

1. Each of the 2 candidates in `scout-eval/C19-R3.json` is merged into `links` or dropped with a screening row giving
   the reason.
2. Each merged entry: identity resolved (OpenAlex plus Crossref, or the arXiv record), `cache_sha256` equals the sha256
   of `docs/pdf/<cache_file>`, locator read, finding at most 2 sentences, numbers match the text; the legal analysis is
   worded as an argument.
3. Directness follows the C19 rule; Stober and Dornis relabelled indirect with the change logged; Agnew et al. stays the
   counted direct link.
4. `argument_note`: at most 4 sentences; names only counted or merged works; concedes that metadata documents origins
   only when present and verified; states the dataset/training-data transfer limit; `argument_note_revision` 4.
5. No other reason, claim field or file outside the three lit files and this feature directory changed; JSON parses;
   CSV keeps 7 columns.
6. Report: "counted 3 + merged pending M", dropped count, and the ledger baseline mismatch for the lead.
