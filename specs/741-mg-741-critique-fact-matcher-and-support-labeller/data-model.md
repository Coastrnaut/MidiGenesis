# Data model: MG-741

## CritiqueFact
| Field | Type | Rule |
|-------|------|------|
| id | string | unique within the set |
| kind | metric, located, direction | required |
| metric | string | registry id |
| value | double | measured value |
| section | string | located only; section name |
| direction | above, below | direction only |
| median | double | direction only |

## CritiqueSection
id, name, startBar, endBar (inclusive, startBar <= endBar).

## CritiqueFactSet
facts, sections, postFacts (optional; post-change metric facts for advice predictions).

## CritiqueMatch
| Field | Type | Rule |
|-------|------|------|
| statement | index | position in the input |
| label | supported, contradicted, unsupported, not_checkable | required |
| reason | number, locator, direction, no_fact, unknown_metric, no_claim, prediction_without_post_facts, or the splitter's not-checkable reason | empty only for supported |
| factId | string | empty when no fact was used |
| stated, measured | optional double | |
| locator | string | as the statement named it |

## Validation report (`midigenesis.r6.critique_match_report.v1`)
set_sha256, n, agreement per construction label, confusion[construction][matcher], disagreements [{id, construction,
matcher, reason}], supported_from_contradicted_or_unsupported (must be 0).

## State
Report: absent -> written once (`--write`) -> frozen; later runs compare only.
