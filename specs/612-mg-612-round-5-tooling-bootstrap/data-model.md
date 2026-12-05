# Data model: MG-612

## Plan documents
| Document | Range | Heading format |
|---|---|---|
| docs/archive/autocreator-round1.md | MG-001..MG-136 | `#### MG-xxx — Title` |
| docs/archive/autocreator-round2.md | MG-137..MG-301 | same |
| docs/archive/autocreator-round3.md | MG-302..MG-581 | same |
| docs/archive/autocreator-round4.md | MG-582..MG-611 | same (byte-identical to the Round 4 `autocreator.md` at 9c033419) |
| autocreator.md | MG-612..MG-643 | same (owner hyphen normalized) |

Entry format unchanged from MG-582 (heading, dependency line, eight-prompt block, post-gate line).

## Ledger record
Schema unchanged; appended records have the MG-582 field set and order; `real_validation` pending with scope for
MG-642, `not_applicable` otherwise.

## Round block `round5`
| Field | Value |
|---|---|
| baseline_revision | 40-hex HEAD at extend |
| baseline_count | 611 |
| new_count | 32 |
| baseline_records_sha256 | sha256 of `canon(features[:611])` |
| plan | `autocreator.md` |
| historical_plan | `docs/archive/autocreator-round4.md` |
| append_manifest | `docs/round5/ledger-append.json` |
| owner_plan | `docs/round5/round5-plan.md` |
| scope_note | text |

Declared total = total of the newest `round<N>` block (+ Round 4 amendment records present while `round4` is newest).
The existing `round4` block (plan `autocreator.md`, a historical fact) is never rewritten.

## Provenance manifest `docs/round5/ledger-append.json`
`format` `midigenesis.round5.ledger_append_provenance`, `historical_count` 611, `new_count` 32, `cumulative_count`
643, `plan`, `owner_plan`, `warning`, `features` (32 records).

## States
Ledger: `pre-extend` (611, round4, no round5) → `extended` (643, round5). Any other combination is invalid.
