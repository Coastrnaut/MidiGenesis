# Research: Live engineering docs in backlog words

Measured read-only on `c034e1d7c`.

## R1 - Classification

| File group | Decision |
|---|---|
| Public docs (5 files) | reword |
| `docs/mcp/tool-catalog.md` | generated; never hand-edited; its one line is kept (`generated`) with its source named, and changes only through a later regeneration |
| `docs/lab/engineering/README.md`, `steer.md`, `backlog.md`, `backlog/README.md`, `backlog/backlog.md`, `backlog/claude-md-proposal.md` | reword living prose; keep quotes and dated entries |
| `backlog/plan.md` | reword the page introduction only; MG allocation entries (`#### MG-NNNN` blocks) kept (`allocation-record`) |
| Runbooks (`process/*.md`, `security/*.md`, four release runbooks) | reword |
| `autocreator.md`, `release/final-reconciliation*`, `release/release-readiness.json`, `release/quality-gate.json` | untouched (dated or generated records) |
| `backlog/coverage-index.tsv`, `docs/metrics/metric-registry.json`, `docs/cli/schema/*.json` | untouched (data) |

`claude-md-proposal.md` is itself a proposal for CLAUDE.md wording: its quoted proposed text is kept (`quoted`); only
its own explanation is reworded.

## R2 - Replacement order

1. A plain date or an MG id that keeps the sentence true ("in Round 6" -> "in December 2026 (MG-644..MG-869)").
2. "current work" for the present batch, "feature backlog" for planned work.
3. A link to a dated record keeps its path (`dated-path`, owner MG-1195).

A line is "a quote" when it is in quotation marks with an owner attribution or time; "a dated entry" when it starts
with a date or names a dated owner decision.

## R3 - Checks

- `docs.links` (MG-1053) before and after: 0 broken links.
- Blob hashes of the untouched files before and after: equal.
- `mg_ledger validate` before and after: identical (allocation entries untouched).
- `mcp.tool_catalog_current` passes (catalog untouched).
