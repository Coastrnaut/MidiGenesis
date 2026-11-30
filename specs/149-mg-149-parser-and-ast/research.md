# Research: MG-149 Parser and AST

## R-149-1 Parsing technique
- **Decision**: hand-written recursive descent (LL(1) with one-token lookahead; LL(2) only for the optional names).
- **Rationale**: the grammar is keyword-led and tiny; recursive descent gives precise locations and simple recovery. Recursion depth is bounded by an explicit counter (only harmony groups nest).
- **Alternatives**: parser generator (rejected: new dependency, opaque recovery); Pratt parser (unnecessary: no expressions by design).

## R-149-2 Recovery strategy
- **Decision**: panic-mode synchronization at statement and item boundaries with iterative bracket balancing.
- **Rationale**: standard, predictable, bounded; avoids cascades within a statement.

## R-149-3 Single validation rule set
- **Decision**: re-validate parsed documents through the MG-147 JSON schema loader.
- **Rationale**: prevents drift between the text and JSON paths (one canonical model, one set of rules).

## R-149-4 Roundtrip oracle
- **Decision**: JSON twins produced independently (Python-generated in MG-147) are the oracle for text parsing.
- **Rationale**: compares against data not produced by the parser under test.

Sources: MG-147 contract §3, MG-148 lexical grammar.
