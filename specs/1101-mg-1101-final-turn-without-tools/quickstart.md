# Quickstart: MG-1101 validation

Build through the token; test `-R "^^(core\.final_turn^|core\.role_tool_use^|cli\.studio\.toolsafety^|r6\.e3[46])"`
plus `^(governance|docs)\.`. Expected: spy counts N+1 with an empty final tool list, invalid replies never resent,
reserve shortfall sends N, resume sends 0; recorded fixtures unchanged. Mock providers only.
