# Research: MG-2128

## R1 Which rules are guaranteed
- Decision: span, positive duration and velocity are guaranteed for every engine; register is guaranteed for pitched
  roles when high - low >= 11 (the registry folds by octaves then); soft rules are never guaranteed.
- Rationale: these are exactly the registry's post-processing steps in `GeneratorRegistry::run`.
- Alternatives: declare guarantees per engine (no metadata exists; a later part may add engine-specific rules).

## R2 Soft rules
- Decision: scale membership (key of the input), strong-beat chord tone (MG-621 strong beat), no same-pitch overlap.
- Rationale: generic, measurable on every pitched render, and already used concepts in the codebase.

## R3 Measuring guaranteed rules
- Decision: measure them on the delivered render like soft rules; the check asserts 0 violations and checked > 0.
- Rationale: the acceptance failure "guaranteed rules never measured".
