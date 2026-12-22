# Research: MG-1984

- Decision: the repair step is a caller-supplied function (candidate + findings -> optional candidate). Rationale: the
  guard stays provider-free and testable with scripted steps; callers that use a model keep their consent and budget
  rules. Alternative (calling an ai::ModelProvider inside the guard) rejected: it would put provider plumbing in the
  album core and is not needed for the AC.
- Decision: one turn is a named constant (kBibleGuardRepairTurns = 1) and the loop is a single call, not a loop with a
  limit, so "unlimited turns" cannot arise from a bad bound.
- Decision: key equality via parseAlbumKey (tonic, mode) against KeySignature (tonic, scale); major = ionian,
  minor = aeolian.
- Decision: instrument range from theory::instrumentForTrack (MG-618); unknown profile or drums: not checked.
