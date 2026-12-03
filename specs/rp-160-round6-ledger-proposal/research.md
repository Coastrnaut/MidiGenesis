# Research: RP-160 Round 6 ledger proposal

## D1 Wrapper
- **Decision**: Mirror docs/round5/ledger-append.json: format, historical_count, new_count, cumulative_count, plan, owner_plan, warning, features; plus batches.
- **Alternatives**: Bare list (rejected: Round 5 precedent).

## D2 Batch algorithm
- **Decision**: Greedy by topological level, then by phase, filling up to 6 slots with features whose file areas do not overlap; research-only features may take 2 extra doc slots per CLAUDE.md.
- **Alternatives**: Manual batches (rejected: error-prone).

## D3 IDs
- **Decision**: R6-001.. in phase order; engineering maps to MG-644.. when the owner starts the round.
- **Alternatives**: Pre-assign MG IDs (forbidden for research).
