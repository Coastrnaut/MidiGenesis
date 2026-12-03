# Contract: C02-R3 merge (worker → lead)

1. All 3 candidates are merged into `links` or dropped with a logged reason.
2. Merged links: identity (OpenAlex plus Crossref or DataCite; the Music Perception date difference noted), sha256
   equal to the `docs/pdf` file, locator read, paraphrase of at most 2 sentences, entailment limited to clause a,
   limitations naming the corpus.
3. Counted links unchanged (Dai 2020, Naruse 2022, Dai 2022).
4. `argument_note`: at most 4 sentences; clause c attributed only to Naruse et al.; concessions stated.
5. No other reason or file changed; JSON parses; CSV columns constant.
