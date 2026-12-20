# Quickstart: Composite ranking resists a one-metric hack (MG-1900)

Prerequisite: a Release build of `mg_evidence`.

1. `ctest --preset agent-ninja-release -R "^evidence[.]composite_resists_hack$"`; expected: passed.
2. By hand: `mg_evidence composite-rank --candidates tests/evidence/g005/composite/damaging.json --weights
   tests/evidence/g005/composite/six-equal.json --json`; expected: `winner` is the honest original, the hack carries
   `composite_first_not_winner: true` ([contracts/cli.md](contracts/cli.md)).
