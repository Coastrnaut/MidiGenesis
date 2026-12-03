# Contract: C02-R2 merge (worker → lead)

1. Both scout-music C02-R2 candidates are merged (links or contrary, as their findings warrant) or dropped with a
   logged reason.
2. Merged entries carry identity (OpenAlex plus Crossref; the preprint via OpenAlex and the arXiv listing), a sha256
   equal to the `docs/pdf` file, a locator read, and a paraphrase of at most 2 sentences.
3. Counted links stay as they were: 3 counted, 2 direct per the matrix. The Theme Transformer directness mismatch is
   only noted.
4. `argument_note`: at most 4 sentences; counted or merged links only; looping inflation and the strongest merged
   contrary finding conceded.
5. No other reason or file changed; JSON parses; CSV columns constant.
