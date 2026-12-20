# Quickstart: MG-3778

Build `mg_core_tests` and `mg_studio_tests` (agent-ninja-release, build token), then run
`ctest --preset agent-ninja-release -R "backlog.cap_0198.ac05|core.section_edit|gui.test_(shorten_preview|section_edit)_panel"`.
Expected: all pass.
