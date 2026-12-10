# Contract: selective regeneration with a supplied strategy registry (MG-1062b)

Internal C++ seam of the Qt-free core (not a user feature; no CLI, MCP, studio or MGL surface).

```text
regenerateRegion(song, spec)            -> same as before: strategies from the built-in catalog
regenerateRegion(song, spec, registry)  -> identical rules, strategies resolved and run from `registry`
```

- Resolution, refusals (`regen.unknown_strategy`, `regen.unknown_stored_strategy`, `regen.context_*`, locks) and the
  atomic commit are the same for both forms; on any refusal the song is unchanged.
- `regenerateRegion(song, spec)` == `regenerateRegion(song, spec, GeneratorRegistry::builtin())` for every input.
