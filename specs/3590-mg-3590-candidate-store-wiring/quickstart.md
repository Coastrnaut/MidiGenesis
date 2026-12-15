# Quickstart: MG-3590 (no provider calls)

1. Build Release via the build token.
2. `ctest --preset agent-ninja-release -R "core.candidate_flow|mcp.candidate_record_tools|gui.candidate_flow|core.protect_writes_refusals|core.candidate_records"` (offscreen).
3. Expected: every contract row; save/reopen keeps ids; Undo restores the base hash; shared-theme edit changes one
   cell; autonomy leaves main unchanged; old project fixtures open with 0 differences.
