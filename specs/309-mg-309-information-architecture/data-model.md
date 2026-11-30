# Data model: MG-309

## Capability row (one Markdown table row in docs/round3/ux/capability-map.md)

| Field | Rule |
|---|---|
| object | backticked; an extracted object name, the family `generatorParam_*`, or `dialog:<id>` / `menu:<id>` for unnamed surfaces; unique |
| kind | action, dock, control, control-family, window, dialog, menu |
| current | where it is today (menu path or dock name) |
| workspace | Compose, Edit, Arrange, Analyze, History, Global |
| level | AI-first, Professional, Both |
| path | non-empty discovery path text |
| steps | integer 0..3 |
| notes | free text; `alias of <object>` marks a duplicate capability |

Validation: extracted ∖ mapped = orphans (fail); mapped(named kinds) ∖ extracted = stale (fail); duplicate object (fail); invalid enum/steps/empty path (fail); level Professional with steps > 3 or with a path not mentioning an AI-first route (`View`, `level switch`, `command search`, `menu`) fails.

## Workspace (information-architecture.md)

name, purpose, primary tasks, regions {header, left, centre, right, bottom}, default panels per level, keyboard entry (Ctrl+1..Ctrl+5).

## Header element

name, source of truth, states.
