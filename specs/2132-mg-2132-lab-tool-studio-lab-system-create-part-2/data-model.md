# Data model: MG-2132

- LabCandidate.rankClass: "" (one-class cycle or non-drum), "drum_groove", "drum_fill"; JSON `rankClass` only when set.
- LabReport.deadZones: list of {strategy, role, seed, candidates [ids, enumeration order], params {name: {low, high}}};
  JSON `deadZones` and Markdown "Parameter dead zones" only when the list is not empty.
- Rank classes are only set when a cycle has drum candidates of both classes (otherwise "" and the joint ranking of
  today).
