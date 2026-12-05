# Research: RP-158 Round 6 inventory

## D1 - Pinned revision for citations
- **Decision**: cite `path:line` at the branch base `f008bc68`.
- **Rationale**: the worktree is clean at that commit; line numbers stay checkable after `main` moves.
- **Alternatives**: cite `origin/main` head (moves under concurrent engineering merges; rejected).

## D2 - Gathering split
- **Decision**: six read-only helpers by pillar (P1; P2; P3; P4; P5a C10-C12; P5b C13, C14, C19), one shared brief, one
  scratchpad output each; lead assembles.
- **Rationale**: claims in a pillar share code areas (e.g. P4 workspace/export), which reduces duplicate reading; P5 has
  six claims, so it is split in two.
- **Alternatives**: one helper per claim (20 agents; too many for the owner's agent cap); single thread (too slow).

## D3 - Which reviewer findings to carry
- **Decision**: red-team reasons with verdict other than "stands" plus latest-review findings naming missing
  measurements of the system (spec Clarifications).
- **Rationale**: those are exactly the items Round 6 can answer with software or experiments.

## D4 - Round 5 credit
- **Decision**: credit pending MG features as "planned full/partial" from their acceptance text only.
- **Rationale**: 4 of 32 have passed; crediting intent as done would overstate coverage.

## D5 - Gap taxonomy
- **Decision**: software-missing, experiment-missing, both, none, literature-only; library-only capability counts as
  software-missing (reachability).
- **Rationale**: matches the owner's request (build what is discussed but missing; run experiments for evidence).
