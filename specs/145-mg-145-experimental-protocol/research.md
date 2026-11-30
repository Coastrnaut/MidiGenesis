# Research: MG-145 Experimental protocol

## R1 Preregistration before tuning
- Decision: Freeze the hypotheses, outcomes, arms, sample sizes and analysis before any round-2 tuning. Record deviations only as new versions with a rationale.
- Rationale: Fixing the analysis in advance separates confirmatory tests from exploratory ones (S087, Nosek et al. 2018, PNAS 115(11):2600-2606; verified as a bibliographic record via Crossref).
- Alternatives: post-hoc reporting, rejected because it allows analysis choice after seeing results.

## R2 Evaluation design for generative music
- Decision: Combine objective metric outcomes with a separate subjective study. Do not treat Turing-style "fool the listener" tests as the primary outcome.
- Sources:
  - S032 and S033: the evaluation literature.
  - S034: the critique of the Turing test as an evaluation.
  - S035 and S036: creativity evaluation procedures.
  - S041 and S042: comparative evaluation and the caveats of likelihood/sample-based measures.

## R3 Listening method
- Decision: Use reference-free ratings and paired comparisons for composition quality.
  - Stimuli are rendered with one fixed renderer and loudness-matched.
  - Arm labels are replaced by random codes.
  - Order is randomised per rater.
- MUSHRA (S037) and BS.1116 (S038) apply only to render-quality comparisons that have a reference; their methods are not reproduced here.
- The full procedure belongs to MG-284.

## R4 Statistics
- Decision: Paired comparisons per prompt and seed use the Wilcoxon signed-rank test with alpha 0.05.
  - Effect sizes are matched-pairs rank-biserial correlations with bootstrap 95% CIs (10 000 resamples, fixed seed).
  - The Holm step-down correction is defined explicitly: sort the m p-values ascending, and reject H(i) while p(i) <= alpha / (m - i + 1).
  - Holm (1979, Scand. J. Statist. 6:65-70) is cited for the method but is not in the register. Its primary page could not be loaded here, so it is marked unverified.
- The minimum sample size is 30 paired observations per comparison, which with 10 holdout prompts means 3 seeds. This is a planning default, not a power analysis; MG-285 must justify the human-study size.

## R5 Sealing a holdout in a public repository
- Decision: The holdout is sealed by a SHA-256 commitment plus automatic leak checks on tuning paths.
- Limitation: the text is public, so sealing relies on procedure and checks, not secrecy. This is documented in protocol.md.
