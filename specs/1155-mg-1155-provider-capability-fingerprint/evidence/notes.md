# MG-1155 implementation notes (lead decisions, reversible)

- Outer send layer: the check runs in RecordingProvider::send (src/ai/consent/audit.cpp), the outermost layer every
  route goes through and the one that writes the audit record, before the pinned-model check and the inner provider.
  It needs the run's audit (first fingerprint per provider and model), which provider.cpp does not hold.
- Diagnostic registry: provider failure codes have no central registry (each code lives at its makeFailure site; the
  mg::err registry is for helper errors). The three codes are added as the `capability.*` row of the studio error-code
  table (src/cli/studio/studio_core.cpp, exit 7 refused, MG-1023) and documented in the contract.
- Run record: the run-level list `capability_fingerprints` is written at the top level of the audit document
  (audit.json), which every run folder carries. tests/tools/real_validation.cpp's result.json writer is not edited here
  (slots 1 and 2 own that file in this batch); adding the same list to result.json is an open item for the lead.
- Spy: a counting stand-in adapter (SpyMock in the test) counts every request that reached the provider; MG-1078's
  transport spy replaces it at the recording gate (T014).
