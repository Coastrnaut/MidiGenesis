# Research: MG-4105

- Decision: retire the route object instead of tracking transports. Rationale: Proof E's runTransport_ and AiVerbPanel's transport_
  keep a shared pointer; a flag on the object reaches every holder. Alternatives: weak pointers in the transports (touches each
  holder, misses future ones); a generation counter checked by callers (same problem).
- Decision: judge the composer run by the key at grant time. Rationale: the chain adapters judge requests against the copy they were
  built with (MG-4071 research); equal keys mean equal judgement. Alternative: cancel on every providerChanged (would end runs on
  unrelated changes, against FR-002).
