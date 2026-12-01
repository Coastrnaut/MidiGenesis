# Contract: region instructions (`midigenesis/orchestration/region_instructions.h`, namespace `mg::orch`)

- `InstructionScope resolveInstruction(const Composition&, const RegionInstruction&)` — pure; `ok()` when no diagnostics.
- `Result<InstructionPayload> instructionPayload(const Composition&, const RegionInstruction&, std::string_view versionLabel)`
  — orch.instruction.invalid when the scope has problems; `payload` JSON and `scopeText`.
- `IngestResult checkInstructionPatch(const Composition& base, const RegionInstruction&, const NotePatch&)` — MG-362
  outcome; extra issue code `ingest.instruction` (note not chosen / not in scope); refusals of MG-362 unchanged.
- `Json regionInstructionToJson(const RegionInstruction&)`, `Result<RegionInstruction> regionInstructionFromJson(const Json&)`.
- `Result<StoredInstruction> saveRegionInstruction(ws::WorkspaceService&, ws::IdGenerator&, std::string_view branch,
  const RegionInstruction&, const TaskActor&, ws::UtcTime)` — person only (orch.instruction.not_permitted), resolves
  against the branch head (orch.instruction.invalid), read-only refused (ws.service.read_only).
- `Result<std::vector<StoredInstruction>> listRegionInstructions(ws::WorkspaceService&)` — oldest first, hash verified
  (orch.instruction.damaged when a record cannot be read).
- `Result<StoredInstruction> loadRegionInstruction(ws::WorkspaceService&, std::string_view hash)`.
