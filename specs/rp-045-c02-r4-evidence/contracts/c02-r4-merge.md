# Contract: C02-R4 merge (worker → lead)

1. All 3 candidates are merged into `links` (indirect) or dropped with a logged reason; the scout directness override
   is logged.
2. Merged links: identity (OpenAlex plus Crossref or arXiv), sha256 equal to the `docs/pdf` file, locator read,
   paraphrase of at most 2 sentences, entailment naming the supported half and the critic type.
3. `no_direct_search` is present with at least 6 queries over at least 2 sources; each has a matching search-log line;
   the closest work is Dai 2026 (partial).
4. `argument_note`: at most 4 sentences; both halves supported by named counted or merged links; the Self-Refine and
   verifiable-task concessions, the same-group concession and the missing music evidence are all stated.
5. Counted links unchanged; Dai 2026 stays partial and stays in contrary; JSON parses; CSV columns constant.
