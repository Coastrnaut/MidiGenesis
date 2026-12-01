# Data model: MG-506 Variant ranking (derived, not stored)

## RankingCriteria
metrics [{metric (registered symbolic), sense more|less|target, weight > 0, low/high for target with 0 <= low <= high <= 1}],
preferenceWeight (>= 0; 0 = not used), diversity (0..1), unknowns known_criteria_only | unknown_last.

## CriterionValue
name ("metric:<id> (<sense>)" | "your choices"), weight, value (0..1 or unknown), raw (normalized metric value or
Bradley-Terry strength), note (measured value and confidence, or why unknown).

## RankedVariant
position (1-based), candidate, criteria, unknown names, knownWeightShare, relevance (unknown when nothing known),
similarity to an earlier position + that position, diversityPenalty, selectionValue, explanation.

## VariantRanking
order, criteria, preference sufficiency / label / number of choices / choice ids used, inputsHash (SHA-256 of canonical
inputs), note (approves nothing; measurements and own choices).
