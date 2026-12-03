# Research: Evidence C14-R2

- **Decision**: Identity checks: Chen and Li via Crossref 10.1145/3514233 and OpenAlex W4221016682 (arXiv 2202.03728
  read); Emmerich and Deutz via Crossref 10.1007/s11047-018-9685-y and OpenAlex W2807637204 (OA publisher PDF read);
  Xin et al. via Crossref/OpenAlex for 10.52202/068431-0988 and arXiv 2209.11379 (empty `openalex` filled with the
  resolved ID); Golovin and Zhang via the PMLR v119 page and OpenAlex search for arXiv 2006.04655 (DataCite DOI).
  Planning pre-check: all four cached hashes (2818a450..., 7d167a4c..., 6c62cbe4..., 17027005...) equal the
  candidates' values. **Rationale**: brief's verification rules. **Alternatives**: trust the scout (rejected).
- **Decision**: Chen and Li → `links`, indirect, `music_domain: false`. **Rationale**: an empirical Pareto-versus-
  weighted comparison (604 cases) supports "a weighted score loses trade-off alternatives"; it concerns search, not
  ranking a fixed pool, so it only explains the X7 null. **Alternatives**: X7 discussion only (lead assigned it to R2).
- **Decision**: Emmerich and Deutz → `links`, indirect, entailment "corroborates Akhter's non-convexity result; also
  states Chebyshev reaches those points". **Rationale**: same mechanism, independent authors. **Alternatives**: drop as
  redundant (rejected: independent corroboration of the only direct-labelled link).
- **Decision**: Xin et al. and Golovin and Zhang → `contrary`, indirect, bearing limited by setting (training-time loss
  weighting; Bayesian optimization theory). **Rationale**: target_reason C14-R2; they show weight sweeps or randomized
  scalarizations recover trade-offs. **Alternatives**: claim-level counterargument only (rejected: brief merges into the
  reason's lists).
- **Decision**: Note answers by scope: the reason compares one fixed weighting (X7's composite used a fixed genre
  profile, never varied); a sweep is many scores. X7 numbers stated as the paper's own counterevidence.
- **Decision**: No new supporting search (target met). **Rationale**: 3 counted, 1 direct.
