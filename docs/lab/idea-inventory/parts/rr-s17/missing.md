# rr-s17 missing and partly done

Slice: docs/lab/round6/ledger-proposal.json (1 file, read in full at f91f77541). Every feature of the proposal is in the ledger as MG-644..869 (168 pass, 58 pending at the pin); no idea in the file lacks an id.

## Process
- R-IDEA-31734 (partly done, dup-of R-IDEA-3234): shared append-only registries (CMake source lists, CTest registration, MCP tool table, CLI command table) are treated as non-areas only in practice; no written rule tells agents planning disjoint-file groups.

## Open ledger work (ledgered, not missing)
- 58 pending features are mostly registered experiment runs and evidence-pack steps (E01-E65 entries, pipeline T16, paper provenance T17, recorded-plan re-analyses T31) that wait on runs of record on the evidence build; listed per theme in the remaining_behaviour column of R-IDEA-31700..31731.
- Planned file paths in the proposal often differ from where the code landed (for example src/cli/studio_*.cpp became src/cli/studio/studio_*.cpp, src/ai/*.cpp moved under src/ai/provider/); not an idea, noted for readers who follow the proposal's `files` lists.
