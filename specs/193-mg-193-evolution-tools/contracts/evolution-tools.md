# Contract: MG-193 evolution tools

| tool | class | capabilities |
|---|---|---|
| `evolve.operators` | read_only | catalog.read |
| `evolve.rank` | read_only | score.read |
| `evolve.mutate` | read_only | score.read |
| `evolve.recombine` | read_only | score.read |
| `evolve.refine` | read_only | score.read |
| `evolve.search` | candidate_write | candidate.write, score.read |

## Guarantees

1. Budget caps: `report.evaluations ≤ max_evaluations ≤ 64` and `≤ population × (generations + 1)`; refine proposals ≤ `iterations`
   ≤ 100; at most `keep ≤ 4` candidates stored.
2. Lineage: every individual's parents are earlier individuals; operation ∈ {initial, mutation, recombination}.
3. Deterministic replay: identical requests on identical targets give identical results when `stop_reason` ≠ `deadline`; each
   stored candidate's `transaction`, applied with `candidate.create`, reproduces its `revision`.
4. Candidates only through `mgl::applyTransaction` (locks, base revision); previews and ranking change nothing; locked material
   is never changed by any tool.
5. Rankings hold for the stated objectives only; results ≤ 256 KiB.

## Errors

`mcp.workspace.*`, `mcp.inspect.not_open|candidate_mismatch`, `mcp.evolve.unknown_strategy`, `mcp.evolve.region`,
`mcp.evolve.no_candidate` (every evaluation rejected), `mcp.evaluate.bad_objective`, `mcp.evaluate.unknown_metric`,
`mutation.*`, `crossover.*`, `refine.*`, `ranking.*`, transaction refusals (`mgl.tx.stale_revision|locked_track|...`),
`mcp.workspace.too_many_candidates`.
