# Research: MG-3024

- R1 Comparison. Decision: the preview's own note fingerprint (`StrategyPreview::fingerprint`, `catalogFingerprint`). Rationale: MG-653 already uses it for "no effect"; same meaning. Alternative: a metric (rejected: not a note change, and would touch metric meaning).
- R2 Values. Decision: declared min and max per setting, others at defaults; seeds 2, 3, 4. Rationale: smallest fixed sweep that finds a dead control; repeatable.
- R3 Seed policy. Decision: `independent` seed line is "by design", not counted. Rationale: such strategies declare that the seed does nothing (MG-253).
- R4 Test strategy. Decision: added to a copy of the built-in registry inside the test (`GeneratorRegistry::add`), never to the catalog.
