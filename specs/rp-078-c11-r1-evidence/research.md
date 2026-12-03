# Research: Evidence C11-R1 (RP-078)

No NEEDS CLARIFICATION remained after clarify. Decisions:

## D1 Candidate roles
- **Decision**: HAL (arxiv:2510.11977) and Zhu et al. (doi:10.52202/085713-5547) go to `links`; Cai et al.
  (arxiv:2504.04715) goes to `contrary`.
- **Rationale**: HAL reports that scaffold and effort settings change cost and accuracy for the same model and
  benchmark; Zhu et al. report that task-setup and reward-code flaws mis-estimate agent performance and that a
  checklist fix reduced overestimation. Both answer "why believe that implementation differences change scores?"
  (why test) and "comparison is confounded because ..." (because test). Cai et al. shows the remote side may serve a
  substitute undetectably, which limits what a client-side contract can fix.
- **Alternatives**: Count Cai et al. as support for C11-R2 (rejected for this task: scout targeted C11-R1; screening row
  cross-references C11-R2 for the lead).

## D2 Directness
- **Decision**: Assess under the C10-C12 definition (mechanism tested in LLM agents or applications); expected
  "direct" for HAL and Zhu et al., with scout value "indirect" kept in `directness_scout`. Cai et al. is contrary; its
  directness field is kept as given.
- **Rationale**: Lead's standing decision; both studies measure implementation effects on LLM-agent scores.
- **Alternatives**: Keep scout labels (rejected: the scout used the generic music-domain definition).

## D3 Identity routes
- **Decision**: HAL: OpenAlex W4415257516 plus arXiv 2510.11977 (DataCite DOI 10.48550 only); check ICLR 2026 venue
  claim against the OpenAlex locations or PDF header, else set `version: preprint`. Zhu et al.: Crossref
  10.52202/085713-5547 first, else OpenAlex W7197047848 and arXiv 2507.02825. Cai et al.: OpenAlex by arXiv ID.
- **Rationale**: Registry-confirmed identity is required before merge.

## D4 Full-text check
- **Decision**: Recompute sha256 of the three cached PDFs (present in `docs/pdf/`, prefixes match), extract text, read
  HAL Sec 1 and Sec 4 findings 5-6 / Fig. 2-3; Zhu et al. Abstract, Sec 1, Sec 5.1-5.3; Cai et al. Sec 4.1, Table 2,
  Fig. 3. Correct any finding that does not match the text.

## D5 Argument note
- **Decision**: Entailment from HELM, Biderman et al., OLMES (counted) plus HAL and Zhu et al. (merged, pending
  re-review): implementation choices outside the model change scores and relative standing, so a common contract
  removes this confound. Concede Sclar/Mizrahi/Tam/OLMES (fixed format is a treatment; vary wording, allow
  model-appropriate formats) and Cai et al. (the contract controls only the client side; record requested and returned
  model ids and dates).
- **Alternatives**: Leave the note unchanged (rejected: the merged contrary item changes the strongest concession).

## D6 Duplicate check
- **Decision**: Compare work_key, DOI and arXiv ID against all C11-R1 links and contrary items, and against the other
  C11 reasons (to note cross-listing), before merging.
