# Contract: MG-1040 clips
- Library: `ProductionOptions::clips` (vector of ClipRequest); `ProductionResult::clips` (records as in data-model.md).
- Files: `clips/<folder>/NN-<track>.mid` (NN = 1-based track index as in stems/).
- stems.json: version 3; `clips` array always present.
- Errors: `production.clip_range` (nothing written).
- Test tool: `smf_contract_tool pack-clips <case> DIR NAME:START:BARS ...` (section form `NAME:@label`).
- Oracle production check accepts versions 1, 2, 3; v3 clips checked as in plan Design 5.
