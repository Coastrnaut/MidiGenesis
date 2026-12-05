# Round-2 experimental protocol (MG-145)

This protocol fixes how round-2 improvements will be judged. It was written before any round-2 tuning
(MG-273 onward). `mg_repo_check protocol` enforces it, and CTest runs that check as `governance.protocol`
and `governance.protocol_negative`.

| File | Content |
|---|---|
| [preregistration-v1.json](preregistration-v1.json) | Hypotheses H1–H4; outcomes O1–O7; arms A0–A4; blinding; sample size; analysis plan; holdout commitment; tuning paths. **Frozen.** |
| [index.json](index.json) | Version index. A frozen version records its SHA-256, and any later edit fails the check. |
| [prompts/tuning.json](prompts/tuning.json) | 30 original prompts (P001–P030) that tuning may use. |
| [prompts/holdout.json](prompts/holdout.json) | 10 original prompts (P031–P040), sealed by the SHA-256 in the preregistration. |
| [human-evidence.json](human-evidence.json) | Listening-study record. Status **pending**: there are no results. |
| [tuning/](tuning/) | Where tuning notes go. Scanned for holdout leaks. |
| [blind-listening.md](blind-listening.md) | MG-284 blind listening procedure and tooling (stimulus preparation, blinding, order, forms, export). No study has been run. |
| [preregistration-v2.json](preregistration-v2.json) | **Draft** version 2 (MG-285): v1 unchanged plus the rater-combination rule, test and bootstrap details, the fixed 12-cell Holm family, exploratory and usability scales and the human-study size. Must be frozen before any rating is collected. |
| [human-study/](human-study/) | MG-285 study package (information sheet, consent, instructions, questionnaire, session plan, analysis, sample size) and status.json (**owner-blocked**: no participants, no ratings). |

## Design in brief

- **Arms:**
  - A0 is the round-1 reference engine.
  - A1 is the round-2 offline system.
  - A2 is A1 without critique iteration (ablation).
  - A3 is A1 without MGL planning (ablation).
  - A4 is A1 with the optional Claude planner. It runs only after the owner gives consent and sets credentials and a budget (MG-167..181).
- **Outcomes:**
  - The metric outcomes are conformance metrics from the registry, which have a stated direction. Descriptors are never used as quality outcomes.
  - The human outcomes are 7-point ratings for coherence and for how well a piece matches its description.
- **Analysis:**
  - Wilcoxon signed-rank on the paired differences for each prompt and seed, with alpha 0.05.
  - Holm step-down correction across the primary comparisons.
  - Rank-biserial effect sizes with bootstrap CIs (10 000 resamples, seed 20261130).
  - Secondary outcomes are exploratory.
- **Sample size:** 10 holdout prompts × 3 seeds gives 30 pairs per comparison. This is a planning default, not a power analysis; MG-285 must justify the size of the human study.
- **Blinding:**
  - Arm labels are replaced with random codes.
  - Order is randomised for each rater.
  - All arms use the same renderer, are trimmed to the same length and are loudness-matched.

## Rules the checker enforces

1. A frozen version never changes. Any amendment is a new version that names its predecessor and gives a rationale.
2. Tuning and holdout prompts are disjoint by identifier and by normalised text. There are at least 40 prompts, and at least 25% are held out.
3. The holdout file must match the hash committed in every frozen version.
4. No declared tuning path may contain a holdout identifier or holdout prompt text.
5. Every outcome must name a registered metric or a defined rating scale.
6. A reproducibility manifest must pin the source revision, the frozen preregistration version, the arm, the prompt, the seed, the engine and metric-registry versions, and the output hashes. Validate one with `mg_repo_check protocol manifest FILE`.
7. The human-evidence record contains only owner-run studies. While it is pending it must contain nothing.

## Limitations

- The repository is public, so the holdout is sealed by procedure (the hash commitment and leak checks), not by secrecy.
- The lead session froze version 1 under the owner's standing autonomous instruction. That is not an owner approval, and the owner may supersede it with version 2.
- **No listening results exist.** Blind listening (MG-284) and the human study (MG-285) are owner-run, and no project document reports human ratings.
- The Holm (1979) citation is not in the research register; its primary page could not be verified here. The procedure is defined explicitly above. S087 (Nosek et al. 2018) supports preregistration in general.
- MG-285 added Wilcoxon (1945, S114), Efron (1979, S115) and Kerby (2014, S116) to the register; Holm (1979) is still unregistered for the same reason.
- The human study (MG-285) is owner-blocked: the package and the analysis exist and are verified on synthetic data only.
