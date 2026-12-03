# Data model: MG-625

## PromptEntry (core, immutable)
| field | type | rule |
|---|---|---|
| id | string | dotted, e.g. `plan.system`; (id, version) unique |
| version | int | >= 1 |
| purpose | string | one line |
| labSource | string | `docs/lab/prompt-kit/<file>` or `MG-593` etc. for historical texts |
| text | string | UTF-8, may hold `{{NAME}}` placeholders (A-Z, 0-9, _) |
| hash | derived | SHA-256 hex of text |

## PlanPromptOptions
| field | default | meaning |
|---|---|---|
| version | 2 | plan prompt and repair version (1 = MG-593) |
| enforceKit | false | `plan.kit.*` findings refuse the reply |
| reasoning | "low" | local reasoning setting sent on the request ("" = model default) |

## PlanReason (+hint)
`code, where, message, hint` — hint optional, <= 300 bytes, serialized in events only when non-empty.

## LlmPlanCheck (+)
`lint` (optional LintReport summary: findings, errors, warnings, skipped), `advisories` (plan.kit.* reasons).

## Kit rule codes
`plan.kit.no_harmony`, `plan.kit.no_bass`, `plan.kit.no_lead`, `plan.kit.no_harmony_part`, `plan.kit.section_length`,
`plan.kit.loop_length`, `plan.kit.avoid_engine`, `plan.kit.unrealised`.

## MelodyChordSlot
`bar (1-based), beat (1-based), symbol, pitchClasses[]`.

## CriticFact / CriticDiff
Fact: `id (F1..), text, flagged`. Diff change: `op, statement, new, evidence[], expected`. Check result: `ok, reasons[]`.

## StructuredRequest.reasoning
"" | off | low | medium | high. Invalid values are refused by the local adapter (`compatible.reasoning_invalid`).
