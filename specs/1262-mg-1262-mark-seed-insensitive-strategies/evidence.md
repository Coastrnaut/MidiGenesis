# Evidence: MG-1262 (slot-1 Release build, 2026-12-12)

- `cli.catalog_seed_sensitive` passed: `catalan_contour` prints `seed_sensitive=false`, `contour_arch` `true`.
- `catalog.lab_seed_sensitive` passed: real routine gives catalan_contour false, contour_arch true, planted
  `planted_seed_blind` false; the always-true stand-in is detected (catalan_contour and the planted strategy measured
  true against expected false); c04 lists catalan_contour as seed-insensitive; all eight committed reports list every
  strategy.
- Observation for the lead: with default parameters many strategies ignore the seed (c02: 5 bass strategies; c04: 18
  sequence strategies; c05: 8 arpeggio strategies; c03/c08: euclid_drum_layers). Reported, not changed.
- `cli.catalog_describe`, `cli.catalog_describe_limits`, `catalog.cli_reachability` still pass. MCP tools unchanged.

- Converge (2026-12-12): converged; every FR/SC and contract line traced to code and a passing test; tasks.md unchanged.
