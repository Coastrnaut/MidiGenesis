# Research: Evidence C01-R2 (RP-039)

## D1 Candidate role
- **Decision**: Grammar-Aligned Decoding → `contrary` (target C01-R2).
- **Rationale**: It confirms that grammar-constrained decoding guarantees well-formed output (supports the "removes
  classes of errors" half) but shows the constrained sampler distorts the model's distribution; the bearing is a cost.
- **Alternatives**: Supporting link (rejected: its contribution is the distortion result; the guarantee is already
  carried by Synchromesh and PICARD).

## D2 Identity route
- **Decision**: Crossref for DOI 10.52202/079017-0774 (NeurIPS 37 proceedings); OpenAlex for arXiv 2405.21047 to
  fill the empty OpenAlex ID.

## D3 Locator check
- **Decision**: Read Abstract, Sec 1 and Sec 4 (Figs 5-7, KL to the grammar-conditioned distribution) in the cached
  arXiv PDF; confirm the tasks are SyGuS and constituency parsing, not music; keep directness indirect.

## D4 Note structure
- **Decision**: Sentence 1: malformed LLM symbolic output measured (ChatMusician). Sentence 2: grammar-constrained
  decoding removes invalid outputs in code/SQL (Synchromesh, PICARD) → joint entailment. Sentence 3: strongest
  counterevidence (fine-tuned 99.6% parseable; MuPT representation fix). Sentence 4: cost side (Tam et al.; GAD
  distortion), with this system's post-generation validation labelled as design and the retry cost conceded.
- **Alternatives**: Drop the design clause (acceptable fallback if 4 sentences cannot hold it).

## D5 Duplicate rule
- **Decision**: Check work_key/DOI/arXiv against C01-R2.contrary only; ChatMusician stays in both lists.
