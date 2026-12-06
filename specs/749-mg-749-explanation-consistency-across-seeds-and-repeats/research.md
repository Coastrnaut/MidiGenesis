# Research: Explanation consistency (MG-749)

## R1 Stability as a faithfulness signal
- Decision: findings should change only when the cited facts change; measure flips of unchanged slices.
- Rationale: Atanasova et al. 2023 (doi:10.18653/v1/2023.acl-short.25) test explanation faithfulness by consistency
  under controlled change; Lanham et al. 2023 (arXiv:2307.13702) and Turpin et al. 2023 (arXiv:2305.04388) show stated
  reasons can move for reasons the explanation does not cite. Here the uncited cause is the song median.
- Alternatives: comparing whole finding lists across seeds (rejected: confounds real local change with median shift).

## R2 Cause of flips
- Decision: report flips as a property of the typicality design (C06-R4): localisation flags a slice by its deviation
  from the median of slices of its kind (src/analysis/localization.cpp), so a slice whose own value is unchanged can
  flip when the rest of the song changes.

## R3 Precision
- Decision: 0.005 on the normalised scale, the MG-741 matcher's two-decimal precision.

## R4 Seeds
- Decision: five per song from the 20261203 family, default 20261203..20261207 (clarification Q1).
