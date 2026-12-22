# Quickstart: MG-2480

Build `mg_core_tests` through the build token, then
`ctest --preset agent-ninja-release -R "^backlog\.r8_207\.|context_scope|privacy_summary"`.
Expected: both print "shared_fields_preview_check: OK"; ac01 logs the planted list being refused.
