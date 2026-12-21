# Research: MG-2605

- Decision: classify by code family (`registry.` = validation). Rationale: every input check of
  GeneratorRegistry::run (registry.unknown, registry.disabled, registry.unknown_param, registry.param_range,
  registry.bad_input) uses that prefix, and engines use their own families (automata.*, af.*, ...). Alternative: a
  separate pre-check before the engine call (duplicates the registry logic; rejected).
- Decision: stage on the structs only. Rationale: the studio JSON schema is read by the E44 evidence census; announcement
  text is in goldens. Alternative: new JSON field (left to a later id).
- Decision: aggregate initialisation of FamilyFallback in the compiler gets one more member at the end so existing
  readers are untouched.
