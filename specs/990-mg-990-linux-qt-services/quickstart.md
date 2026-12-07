# Quickstart: MG-990

Build agent-ninja-release through the token, then
`ctest --preset agent-ninja-release -R "^(qt\.r7_linux_services|test_fluidsynth_loader|test_projectm_loader|test_sandbox|test_workspace_lock.*|.*project_lock.*)$" --timeout 900`.
Expected on Windows: all pass; Linux-only cases report `SKIP Linux only`. On Linux (L4 CI): the lock, loader and
refusal cases run.
