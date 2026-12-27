# Contract: scoped alternatives and restyle (MG-1451)

`scopedAlternatives(service, ids, AlternativesRequest, at) -> Result<std::vector<Alternative>>`
`restyleCandidate(service, ids, RestyleRequest, at) -> Result<RestyleResult>`

Guarantees: main head and token unchanged; every note outside the scope byte-identical (checked before anything is stored; a failure stores nothing); each alternative on its own draft branch; metric changes are measures only (unknown stays unknown); no provider call. Restyle: melody track notes and sections byte-identical.

JSON (CLI/MCP view): `{"alternatives":[{"candidate":"...","branch":"choose/region-1","seed":43,"duplicate_of":"","metric_changes":[{"id":"...","base":0.4,"after":0.5}]}]}`
