# Round 3 AI composer workspace controls (MG-457..MG-461). Included from tests/CMakeLists.txt. Qt-free checks link only
# mg_core and run in every preset including core-only; the Qt panel tests live in tests/gui (globbed).

# MG-457: variant jobs (request before work, seeds, candidates, refusals, cumulative limits, interrupted jobs, reload).
add_executable(variant_jobs_check core_standalone/variant_jobs_check.cpp)
target_link_libraries(variant_jobs_check PRIVATE mg_core)
mg_apply_flags(variant_jobs_check)
add_test(NAME core.variant_jobs COMMAND variant_jobs_check)
set_tests_properties(core.variant_jobs PROPERTIES PASS_REGULAR_EXPRESSION "variant_jobs_check: OK" TIMEOUT 300)
