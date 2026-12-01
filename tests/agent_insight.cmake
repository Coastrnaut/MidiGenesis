# Round 3 agent contribution visualization - findings, handoffs, conflicts, result summaries and stage history
# (MG-472..MG-476). Included from tests/CMakeLists.txt. Qt-free checks link only mg_core and run in every preset
# including core-only; the Qt panel tests live in tests/gui.

# MG-472: agent findings view - critic findings records (validated, idempotent, refusals), findings from critic,
# rationale and critique round records with recorded severity only, order, navigation targets (ticks, sections, present
# and missing notes), registry caveats, stated-finding label, damaged records as notes, read-only, 64x64 timing smoke.
add_executable(agent_findings_check core_standalone/agent_findings_check.cpp)
target_link_libraries(agent_findings_check PRIVATE mg_core)
mg_apply_flags(agent_findings_check)
add_test(NAME core.agent_findings COMMAND agent_findings_check)
set_tests_properties(core.agent_findings PROPERTIES PASS_REGULAR_EXPRESSION "agent_findings_check: OK" TIMEOUT 300)
