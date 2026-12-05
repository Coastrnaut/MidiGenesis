# Data model: RP-177

## Direction

| Field | Rule |
|---|---|
| id | `<theme letter>-NN` in theme files (A-01); `OPP-NN` in the merged file with `from: A-01[, C-03]` |
| title | one line |
| theme | A, B, C or D |
| novelty | versus Round 6 (nearest R6 ids) and versus the read literature |
| sources | >= 2 Read sources (distinct work keys) |
| code_gap | >= 1 Code gap |
| change | proposed change, product-level, naming the subsystem |
| acceptance_test | falsifiable: an observable plus a threshold or pass/fail condition, offline by default |
| size | S (<= 1 h), M (<= 3 h), L (> 3 h, with `parts:` list each <= 3 h) |
| placement | `Round 7 backlog proposal` / `strengthens R6-xxx` / `owner decision` |
| constraints | C1..C6 each `ok` with a half-line reason |
| risks | at least one risk |
| score | merged file only: five criterion scores, weighted total, one-line justification each |

Validation: all fields non-empty; placement `strengthens` entries do not count towards the 12.

## Read source

`work_key` (as in sources.json, or `arxiv:`, `doi:` for open literature), `locator` (section/page/table/figure),
`read_via` (cache path or open-access URL), optional `quote` (< 15 words), `kind` (counted / red-team / contrary /
open).

## Code gap

`path:line` (relative to the repo root), `tree` (commit hash or `pin f30c9b8d`), `note`; or `absent: <search run>`
when the gap is a missing capability.

## Dedup verdict

`direction`, `r6_inspected` (list of R6 ids), `verdict` (new / strengthens R6-xxx), `reason`.

## Rejected candidate

`title`, `source`, `failed_check` (C1..C6 or "duplicate"), `note`.

## Constraint checks

C1 no specialized neural music model, training, tokenizer expansion or distillation; C2 Claude only via official API
or MCP, local Qwen optional; C3 core Qt-free and network-free; C4 offline default, consent before any connection;
C5 no artist imitation; C6 agent-completable without an owner gate (paid or local-model arms optional, non-blocking).

## Lifecycle

candidate (theme file) -> deduped (new / strengthens / rejected) -> scored -> ranked -> handed off (top 8).
