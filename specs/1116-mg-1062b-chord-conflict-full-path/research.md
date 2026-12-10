# Research: MG-1062b

## R1: How can a test reach a strategy the built-in catalog does not hold?

- Decision: an overload of `regenerateRegion` taking `const gen::GeneratorRegistry&`.
- Rationale: `GeneratorRegistry` is already an instantiable type with `add` (tests such as `pipeline_check.cpp` and
  `register_planner_check.cpp` build their own); `resolveStoredStrategy` already takes a registry. Passing it keeps the
  product catalog immutable and has no global state.
- Alternatives: mutating `builtin()` through a cast (undefined behaviour on a static const object, leaks into other
  tests); a test switch in `RegenSpec` (reachable from product callers that build specs); searching seeds for a
  built-in strategy that happens to end on the right note (MG-1062 T016 found 0 of 160; fragile against catalog changes).

## R2: Does the MG-1061 context step keep the final-beat note?

- Decision: assert it through the control case: with [60,67] the note at the last beat is present with pitch 62. If the
  context step dropped or delayed it, the control fails and the fixture is wrong (not the product).

## R3: Which chord sounds on the final beat?

- Decision: G (pitch classes 7, 11, 2) on bar 3 in the MG-1062 fixture; register [63,66] holds none of them, so any
  in-register final note that is not a G tone is refused; 64 (E) is in the register and not a G tone.
