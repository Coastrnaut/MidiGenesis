# Research: Validity results into metric cards and paper tables (MG-807)

## R1. Where the fold lives
- Decision: a `validity` command in scripts/experiments/evidence.py.
- Rationale: evidence.py holds the R6-058 results registry the fold must go through; CLAUDE.md asks for few, readable
  experiment files. The prompt's scripts/experiments/validity.py is replaced by this command (Clarification Q5).
- Alternatives: a new validity.py (rejected: one more file importing evidence.py for its registry).

## R2. How the source hash travels with a card citation
- Decision: an index.json beside the card-results files maps each to its source result.json sha256.
- Rationale: the card renderer's parser (MG-733) refuses unknown keys in a card-results file; the card already cites
  file, file sha256 and entry hash, so the index closes the chain to the registry without a C++ change.
- Alternatives: embed the source hash in the entry field (rejected: overloads a field the renderer prints).

## R3. E41 verdict states
- Decision: only `held` and `violated` pairs become verdicts; `unchecked`, `outside` and inapplicable stay `untested`.
- Rationale: the card's relation vocabulary is holds|fails; anything else would invent a verdict (spec edge case).

## R4. E44 effective number
- Decision: in the summary only.
- Rationale: the card format has redundancy {cluster, partners} and no per-metric field for a matrix-level number.

## R5. E43 mapping
- Decision: held until MG-800's result contract is on main (implementation hold); the spec fixes only the target
  fields and verdict words.
