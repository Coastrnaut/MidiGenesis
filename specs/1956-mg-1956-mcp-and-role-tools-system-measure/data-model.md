# Data model: MG-1956

- **ParameterDomain**: name, kind (boolean, enum, integer, number, seed, uncovered), values (Json, in order),
  seedRange per value (none, declared, control), exhaustive (bool), notes (strings), required (bool).
  Optional parameters get a last value "absent" (the argument is left out).
- **CombinationSet**: mode ("full_product" or "pairwise"), size, productSize (saturating at 2^63-1), rows (indices
  into each domain).
- **Collision**: tool, arguments (Json object), seedRange, reason.
- **FailedCall**: tool, arguments, content.
- **ToolScreen**: tool name, domains, combination set, refused (reason when a required parameter is uncovered).
- **ScreenReport**: screenSeed, tools, collisions, failedCalls, declaredCollisions, controlCollisions, verdict
  ("pass" or "fail"), statement.
