# Contract: identifiers of pinned studio runs (MG-883)

- `studio <command> --project DIR --seed S --clock T`: identifiers are a deterministic function of S, T and the
  project's stored events created at T. A first pinned write at T mints what it minted before MG-883; a later pinned
  write at T mints new identifiers; no run fails with `ws.store.constraint` because of a repeated pin.
- Runs without `--seed` or `--clock`, and runs on `--input FILE`, are unchanged.
- Core API: `mg::ws::pinnedRunSeed(seed, ordinal)`, `mg::ws::pinnedRunOrdinal(reader, clock)`.
