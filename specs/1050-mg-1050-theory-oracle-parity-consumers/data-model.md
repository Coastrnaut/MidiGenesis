# Data model: MG-1050

## Parity cell
`set (v1|v2) | passage id | definitions | profile | result identical|fallback|failure | max relative diff | first
differing field`. Only the summary and failures are printed; all cells go to `<build>/oracles/theory/parity/cells.tsv`.

## Synthetic replay passage
`tests/oracles/theory/boundary/passages/<e51|e52>_<n>.notes.json` (mg.theory.notes/1, hand-built, `passage_id`
`synthetic-e51-<n>`), with `expected/<same>.json`: `{"entry": "E51"|"E52", "working": text, "findings": [{rule_id,
tick, voices, subtype?}]}` or `{"entry": "E52", "key": {key, tied, margin, tol: "abs:0.00005"}}`.

## Invariant map row (existing schema, MG-1016)
`entry | invariant | kind (native-new) | test | assertion | successor | notes`.

## Parity log header and divergence row (FR-013, FR-014)
Header lines: `shared-input: development passages from the product fixture generator`, `claim: port fidelity to the
frozen Python reference, not correctness`, `frozen-list: <reference protocol path> <n files> ok`.
Divergence row: `passage | definitions | profile | field | native | reference | proposed_class | ruling: pending`.
