# Data model: MG-1742

- **Agent build preset**: entry of `buildPresets` whose `name` starts with `agent-`; required `jobs` = 8.
- **Agent test preset**: entry of `testPresets` whose `name` starts with `agent-`; resolved `execution.jobs` = 8, from
  the preset or the nearest preset of its `inherits` chain (string or first list element, depth-first, at most 10 levels)
  that sets it.
- **Problem**: `<kind> preset <name>: <no job limit | jobs <value> (want 8) | inherits unknown preset <x>>`, or
  `no agent <kind> preset`.
