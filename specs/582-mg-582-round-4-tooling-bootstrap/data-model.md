# Data model: MG-582

## Plan document
| Document | Range | Heading format |
|---|---|---|
| docs/archive/autocreator-round1.md | MG-001..MG-136 | `#### MG-xxx — Title` |
| docs/archive/autocreator-round2.md | MG-137..MG-301 | same |
| docs/archive/autocreator-round3.md | MG-302..MG-581 | same (byte-identical to the Round 3 `autocreator.md`) |
| autocreator.md | MG-582..MG-610 | same (owner hyphen normalized) |

Entry = heading, blank, `**Dependency:** A[, B]. **Spec slug:** s. **Scope:** text. **Acceptance:** text.`, prompt block (```text, 8 `/speckit-*` lines), `**Post-gate:**` line.

## Ledger record (unchanged schema)
Identity: id, name, phase, predecessors, slug, spec_path, scope, acceptance. Progress: state, attempts,
source_revision, started_utc, updated_utc, checks, evidence, blocker, divergence, notes, real_validation, next_action.
Appended record: state `pending`, attempts 0, nulls/empties, next_action `bind feature and execute actual SpecKit workflow`.

## Round block `round4`
| Field | Value |
|---|---|
| baseline_revision | 40-hex HEAD at extend |
| baseline_count | 581 |
| new_count | 29 |
| baseline_records_sha256 | sha256 of `canon(features[:581])` (sorted keys, compact, UTF-8, ensure_ascii False) |
| plan | `autocreator.md` |
| historical_plan | `docs/archive/autocreator-round3.md` |
| append_manifest | `docs/round4/ledger-append.json` |
| scope_note | text |

Declared total = max over `round<N>` blocks of baseline_count + new_count.

## Provenance manifest `docs/round4/ledger-append.json`
`format` `midigenesis.round4.ledger_append_provenance`, `historical_count` 581, `new_count` 29, `cumulative_count` 610,
`plan`, `warning`, `features` (29 records exactly as appended).

## States
Ledger: `pre-extend` (581, no round4) → `extended` (610, round4). Any other combination is invalid.
