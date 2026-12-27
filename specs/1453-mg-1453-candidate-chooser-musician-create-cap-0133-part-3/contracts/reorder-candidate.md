# Contract: section reorder candidate (MG-1453)
`reorderSectionsCandidate(service, ReorderRequest) -> Result<ReorderCandidate>`
`inverseReorderCandidate(service, branch) -> Result<ReorderCandidate>`
Guarantees: main head and token unchanged; one draft branch per call; inverse(reorder(song)) has plan canonical bytes and `writeSmf(compositionToSmf(...))` bytes equal to the song's; no provider call.
JSON view: `{"branch":"reorder/1","permutation":[0,2,1,3,4],"inverse":[0,2,1,3,4],"plan":"permuted","notices":[...]}`
