# Quickstart: MG-3680 amendment 001

## Build

Build Release through the build token (CLAUDE.md slot rules), using the `agent-ninja-release` preset.

## Run the planted checks

```
ctest --preset agent-ninja-release -R "^(core|cli)\.factory_reprove$"
```

Expected results:

- `core.factory_reprove` prints `factory_reprove_check: OK`. It plants these cases:
  - re-export equal;
  - credit only;
  - one extra control event;
  - one changed note;
  - a chart that builds nothing;
  - an unsafe id;
  - a missing credit;
  - an unknown or repeated label;
  - a record without a reason;
  - per-label counts and the census.tsv rows.
- `cli.factory_reprove` prints `cli.factory_reprove: OK`. It runs the funk-002 dev chart as a re-export with its own
  credit (reproved) and with another credit (credit only), plus a record item. It checks census.tsv and the
  `reexport/` files, and that the archived files are unchanged.

## Run on real data (not part of this branch)

Music writes the plan from its own ledgers: the 200 credited V2 sheets with their V1 credits, and one item per census
row. The census gate runs it on the gated build, and the outputs stay in Music's run folder. Engineering runs no real
song.
