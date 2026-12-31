# MG-639: build-description checks (script mode, no compiler; every preset incl. core-only).
add_test(NAME build.compiler_cache
         COMMAND ${CMAKE_COMMAND} "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/build_compiler_cache"
                 "-DREAL_CACHE=${CMAKE_BINARY_DIR}/CMakeCache.txt"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/compiler_cache_test.cmake")
set_tests_properties(build.compiler_cache PROPERTIES PASS_REGULAR_EXPRESSION "compiler_cache: OK")
# Owner process speed-ups 2026-12-04: sccache is opt-in (MIDIGENESIS_SCCACHE); the real tree changes nothing without it.
add_test(NAME build.sccache_optin
         COMMAND ${CMAKE_COMMAND} "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/build_sccache_optin"
                 "-DREAL_CACHE=${CMAKE_BINARY_DIR}/CMakeCache.txt"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/sccache_optin_test.cmake")
set_tests_properties(build.sccache_optin PROPERTIES PASS_REGULAR_EXPRESSION "sccache_optin: OK")
add_test(NAME build.autogen_guard
         COMMAND ${CMAKE_COMMAND} "-DFIXTURES=${MG_FIXTURE_DIR}/autogen_guard"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/autogen_guard_test.cmake")
set_tests_properties(build.autogen_guard PROPERTIES PASS_REGULAR_EXPRESSION "autogen_guard: OK")
# Gate fix 2026-12-11: registered in every tree so the test list (and tests/test-audit.tsv) is the same for the Visual Studio and
# Ninja generators; a tree without a Visual Studio project file reports the test as skipped, never as passed.
if(CMAKE_GENERATOR MATCHES "^Visual Studio")
    set(_mg_vs_project "$<TARGET_PROPERTY:mg_core,BINARY_DIR>/mg_core.vcxproj")
else()
    set(_mg_vs_project "")
endif()
add_test(NAME build.parallel_compile
         COMMAND ${CMAKE_COMMAND} "-DPROJECT_FILE=${_mg_vs_project}"
                 "-DENABLED=${MIDIGENESIS_VS_PARALLEL_COMPILE}" "-DPROCESSES=${MIDIGENESIS_VS_COMPILE_PROCESSES}"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/parallel_compile_test.cmake")
set_tests_properties(build.parallel_compile PROPERTIES PASS_REGULAR_EXPRESSION "parallel_compile: OK"
                     SKIP_REGULAR_EXPRESSION "parallel_compile: SKIP")
# B6: the configure-time Qt-free core guard (cmake/MidiGenesisQtFreeGuard.cmake) fires for Qt and network links reached
# directly, transitively, through imported targets, inside generator expressions and as library files.
add_test(NAME build.qt_free_core_guard
         COMMAND ${CMAKE_COMMAND} "-DFIXTURE=${MG_FIXTURE_DIR}/qt_free_guard"
                 "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/build_qt_free_guard"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/qt_free_guard_test.cmake")
set_tests_properties(build.qt_free_core_guard PROPERTIES PASS_REGULAR_EXPRESSION "qt_free_guard: OK" TIMEOUT 300)
# MG-1011 (the refactor plan F27-A): CI concurrency/cancel policy of the three workflow files, with eleven planted cases
# (specs/1011-mg-1011-ci-signal-concurrency-cancel-policy/contracts/ci-policy-check.md). Script only, every preset.
add_test(NAME build.ci_signal_policy
         COMMAND ${CMAKE_COMMAND} "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/build_ci_signal_policy"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/ci_signal_policy_test.cmake")
set_tests_properties(build.ci_signal_policy PROPERTIES PASS_REGULAR_EXPRESSION "ci_signal_policy: OK" TIMEOUT 120)
# The Windows CI compiler cache (cmake/ci_compiler_cache.cmake): which artifact is taken, what is packed, which object files a
# shard compiles. Made-up data only; the part with the shards needs a Ninja build.
add_test(NAME build.ci_compiler_cache
         COMMAND ${CMAKE_COMMAND} "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/build_ci_compiler_cache" "-DMAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/ci_compiler_cache_test.cmake")
set_tests_properties(build.ci_compiler_cache PROPERTIES PASS_REGULAR_EXPRESSION "ci_compiler_cache: OK" TIMEOUT 120)
# MG-1012 (the refactor plan F27-B): release-folder manifest tool (cmake/repro_manifest.cmake) on planted folders, the committed
# bin-root manifest and the reproducible-paths option's source declaration
# (specs/1012-mg-1012-byte-equal-release-folder-manifest/contracts/repro-manifest.md). Never reads out/r6-evidence.
add_test(NAME build.repro_manifest
         COMMAND ${CMAKE_COMMAND} "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/build_repro_manifest"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/repro_manifest_test.cmake")
set_tests_properties(build.repro_manifest PROPERTIES PASS_REGULAR_EXPRESSION "repro_manifest_test: OK" TIMEOUT 300)
# MG-3064: the two-clean-builds comparison stays the manual windows-ci job repro-release (never on push, a schedule or in
# CTest), the job keeps two folders without cache, and /Brepro stays on (cmake/repro_policy.cmake, 16 planted copies;
# specs/3064-mg-3064-additions-mg-1012-eng/contracts/repro-policy.md). Reads text only.
add_test(NAME build.repro_dispatch_policy
         COMMAND ${CMAKE_COMMAND} "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/build_repro_dispatch_policy"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/repro_policy_test.cmake")
set_tests_properties(build.repro_dispatch_policy PROPERTIES PASS_REGULAR_EXPRESSION "repro_dispatch_policy_test: OK" TIMEOUT 120)
# MG-1013 (the refactor plan F27-C): tools/research-tools option split, core-only build (refactor group F27-AC01), oracle warnings (AC02),
# incremental graph (AC03) and FP flags on the new blocks (AC06)
# (specs/1013-mg-1013-tools-tests-research-tools-build/contracts/build-options.md). Each prints `SKIPPED:` (never a
# pass) where the host has no Ninja or cannot use the build's compiler. All files stay under WORK.
add_test(NAME build.core_only
         COMMAND ${CMAKE_COMMAND} "-DSOURCE=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/build_core_only"
                 "-DCXX=${CMAKE_CXX_COMPILER}" "-DMAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}" "-DGENERATOR=${CMAKE_GENERATOR}"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/core_only_test.cmake")
add_test(NAME build.oracle_warnings
         COMMAND ${CMAKE_COMMAND} "-DSOURCE=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/build_oracle_warnings"
                 "-DCXX=${CMAKE_CXX_COMPILER}" "-DMAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}" "-DGENERATOR=${CMAKE_GENERATOR}"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/oracle_warnings_test.cmake")
add_test(NAME build.incremental_graph
         COMMAND ${CMAKE_COMMAND} "-DSOURCE=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/build_incremental_graph"
                 "-DCXX=${CMAKE_CXX_COMPILER}" "-DMAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}" "-DGENERATOR=${CMAKE_GENERATOR}"
                 "-DREPO_CHECK=$<TARGET_FILE:mg_repo_check>" "-DBUILD_DIR=${CMAKE_BINARY_DIR}"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/incremental_graph_test.cmake")
add_test(NAME build.option_split_fp
         COMMAND ${CMAKE_COMMAND} "-DSOURCE=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/build_option_split_fp"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/option_split_fp_test.cmake")
set_tests_properties(build.core_only PROPERTIES PASS_REGULAR_EXPRESSION "core_only: OK" SKIP_REGULAR_EXPRESSION "SKIPPED:" TIMEOUT 900)
set_tests_properties(build.oracle_warnings PROPERTIES PASS_REGULAR_EXPRESSION "oracle_warnings: OK" SKIP_REGULAR_EXPRESSION "SKIPPED:" TIMEOUT 900)
set_tests_properties(build.incremental_graph PROPERTIES PASS_REGULAR_EXPRESSION "incremental_graph: OK" SKIP_REGULAR_EXPRESSION "SKIPPED:" TIMEOUT 900)
set_tests_properties(build.option_split_fp PROPERTIES PASS_REGULAR_EXPRESSION "option_split_fp: OK" TIMEOUT 600)

# MG-1014 (the refactor plan F27-D / F26): tier labels, refusals and reconciliation; full gate vs fast run and unavailable checks.
# MG-1081: the paid-run client mg_real_run is its own executable, never a test program (configure-time facts only).
add_test(NAME build.real_run_split
         COMMAND ${CMAKE_COMMAND} "-DSOURCE=${PROJECT_SOURCE_DIR}" "-DBUILD_DIR=${CMAKE_BINARY_DIR}"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/real_run_split_test.cmake")
# MG-4831: no other test than real.windows_credential_store can reach this computer's key store.
add_test(NAME build.tests_off_real_store
         COMMAND ${CMAKE_COMMAND} "-DSOURCE=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/tests_off_real_store"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/tests_off_real_store_test.cmake")
# build.tiers runs as four parts side by side (tiers_test.cmake -DPART, each its own WORK); only the real part reads the build.
foreach(_tp labels t1-t6 t7-t13 real)
    string(REPLACE "-" "_" _tn "${_tp}")
    set(_tb "")
    if(_tp STREQUAL "real")
        set(_tb "-DBUILD_DIR=${CMAKE_BINARY_DIR}" "-DCONFIG=$<CONFIG>")
    endif()
    add_test(NAME build.tiers_${_tn}
             COMMAND ${CMAKE_COMMAND} "-DSOURCE=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/build_tiers_${_tn}"
                     "-DMAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}" ${_tb} "-DPART=${_tp}" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/tiers_test.cmake")
    set_tests_properties(build.tiers_${_tn} PROPERTIES PASS_REGULAR_EXPRESSION "tiers_test: OK" SKIP_REGULAR_EXPRESSION "SKIPPED:"
                         TIMEOUT 900)
endforeach()
add_test(NAME build.tier_gate
         COMMAND ${CMAKE_COMMAND} "-DSOURCE=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/build_tier_gate"
                 "-DMAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/tier_gate_test.cmake")
set_tests_properties(build.tier_gate PROPERTIES PASS_REGULAR_EXPRESSION "tier_gate: OK" SKIP_REGULAR_EXPRESSION "SKIPPED:" TIMEOUT 900)
# Shared compiler cache between build folders: which product targets may share, and no product file uses a word that
# hides its folder from sccache. Configures small planted projects with Ninja; skipped when ninja is not installed.
add_test(NAME build.shared_cache
         COMMAND ${CMAKE_COMMAND} "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/build_shared_cache" "-DCXX=${CMAKE_CXX_COMPILER}"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/shared_cache_test.cmake")
set_tests_properties(build.shared_cache PROPERTIES PASS_REGULAR_EXPRESSION "shared_cache: OK"
                     SKIP_REGULAR_EXPRESSION "SKIPPED:" TIMEOUT 300)
# MG-3456: song index tool (cmake/song_index.cmake) on planted folders
# (specs/3456-mg-3456-offline-song-indexes/contracts/song-index.md). Never reads the results repository.
add_test(NAME build.song_index
         COMMAND ${CMAKE_COMMAND} "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/build_song_index"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/song_index_test.cmake")
set_tests_properties(build.song_index PROPERTIES TIMEOUT 120) # judged by its exit code
# MG-2769: a warning in the core library stops a GCC or Clang build when MIDIGENESIS_CORE_WARNINGS_AS_ERRORS is ON (the Linux
# presets), shown on a planted project with the real flag functions.
add_test(NAME build.core_warnings_fatal
         COMMAND ${CMAKE_COMMAND} "-DSOURCE=${PROJECT_SOURCE_DIR}" "-DWORK=${CMAKE_CURRENT_BINARY_DIR}/build_core_warnings_fatal"
                 "-DCXX=${CMAKE_CXX_COMPILER}" "-DMAKE_PROGRAM=${CMAKE_MAKE_PROGRAM}" "-DGENERATOR=${CMAKE_GENERATOR}"
                 -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/core_warnings_fatal_test.cmake")
set_tests_properties(build.core_warnings_fatal PROPERTIES PASS_REGULAR_EXPRESSION "core_warnings_fatal: OK" SKIP_REGULAR_EXPRESSION "SKIPPED:" TIMEOUT 900)

# MG-1742 (CAP-0272 AC-2): the agent build and test job limit (8) is set in CMakePresets.json, not only in wrappers.
add_test(NAME backlog.cap_0272.ac02_job_limit_in_presets
         COMMAND ${CMAKE_COMMAND} "-DROOT=${PROJECT_SOURCE_DIR}" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/preset_job_limits_test.cmake")
set_tests_properties(backlog.cap_0272.ac02_job_limit_in_presets PROPERTIES PASS_REGULAR_EXPRESSION "job limits in presets: OK" TIMEOUT 120)
