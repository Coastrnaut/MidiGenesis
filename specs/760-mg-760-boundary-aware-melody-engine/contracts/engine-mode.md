# Contract: engine mode (MG-760)

- `midigenesis mgl compile FILE.mgl --out OUT.mid [--seed S] [--engine-mode default|boundary-aware]`:
  default when absent; other value: exit 2, message names `default` and `boundary-aware`.
- `midigenesis_ws studio reproduce --mgl FILE --seed S [--engine-mode default|boundary-aware] --json`: JSON gains
  `engine_mode` (string, enum default|boundary-aware); other value: `studio.usage.engine_mode`, exit 2.
- Same plan, seed and mode give the same SMF bytes from both commands.
- Boundary-aware: each pitched lead ENGINE cell ends on a closing tone held to the cell end, where placeable;
  everything else byte-identical to default.
