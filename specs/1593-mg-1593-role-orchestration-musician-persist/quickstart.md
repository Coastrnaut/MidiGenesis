# Quickstart: MG-1593

With QT_QPA_PLATFORM=offscreen: `ctest --preset agent-ninja-release -R "^backlog\.cap_0217\.ac01_port_role_tool_option_main_product$"`.
Expected: pass; the mock provider receives 0 tool definitions in the tools-off run.
