# Module boundaries (MG-009):
#   mg_core      : core, midi, theory, generators, analysis, evolution, export, mgl, orchestration, workspace, pianoroll, timeline, arrange, shell, composer (pure C++20, NO Qt)
#   midigenesis  : CLI executable, links mg_core only
#   mg_qtsupport : Qt Core/Network/Sql/Multimedia services (AI client, library DB, playback)
#   midigenesis_studio : Qt Widgets GUI, links mg_qtsupport + mg_core
#   Inside mg_core, MG-1029 (R8F09-AC03) builds midi, ai, analysis and export as named OBJECT units (mg_midi, mg_ai,
#   mg_analysis, mg_export) whose sources may sit in capability subfolders; MG-1030 (R8F10) adds generators and
#   orchestration (mg_generators, mg_orchestration) at their old places. Every other module is an internal OBJECT
#   unit mg_core_<module>: an archive lists objects of OBJECT units before a target's own sources, so only with every
#   module a unit does mg_core keep its member order (modules in MG_CORE_MODULES order, then the generated sources).
#   Each unit compiles with mg_core's exact settings, so mg_core, its link closure and the programs stay as before.
set(MG_CORE_MODULES core midi theory generators ai analysis evolution export mgl orchestration workspace pianoroll timeline arrange shell composer)
set(MG_CORE_UNITS midi generators ai analysis export orchestration)
set(MG_CORE_SOURCES "")
set(MG_CORE_UNIT_TARGETS "")
foreach(mod IN LISTS MG_CORE_MODULES)
    if(mod IN_LIST MG_CORE_UNITS)
        set(_unit mg_${mod})
        file(GLOB_RECURSE _src CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/${mod}/*.cpp")
    else()
        set(_unit mg_core_${mod})
        file(GLOB _src CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/${mod}/*.cpp")
    endif()
    # Sorted by file name (the order of the former flat glob), so a source moving into a subfolder keeps its place.
    set(_byname "")
    foreach(_f IN LISTS _src)
        get_filename_component(_n "${_f}" NAME)
        list(APPEND _byname "${_n}|${_f}")
    endforeach()
    list(SORT _byname)
    set(_src "")
    foreach(_e IN LISTS _byname)
        string(REGEX REPLACE "^[^|]*\\|" "" _f "${_e}")
        list(APPEND _src "${_f}")
    endforeach()
    add_library(${_unit} OBJECT ${_src})
    list(APPEND MG_CORE_UNIT_TARGETS ${_unit})
    list(APPEND MG_CORE_SOURCES "$<TARGET_OBJECTS:${_unit}>")
endforeach()
file(GLOB_RECURSE MG_CORE_HEADERS CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/include/midigenesis/*.h")
list(FILTER MG_CORE_HEADERS EXCLUDE REGEX "/(qt|gui|workspace_qt)/")

# MG-319: workspace schema migrations embedded as byte arrays (no runtime schema file reads).
include(MidiGenesisWorkspaceSchema)
mg_embed_workspace_schema(MG_WORKSPACE_SCHEMA_SOURCE)
list(APPEND MG_CORE_SOURCES "${MG_WORKSPACE_SCHEMA_SOURCE}")
# MG-986 (Round 7 L2): the platform seam (include/midigenesis/core/platform.h). One portable source plus exactly one
# implementation file per platform, chosen here, so no implementation file tests a platform macro. Qt-free and
# network-free; mg_core links it PUBLIC, and tools that link no mg_core (mg_ledger, mg_job_run) may link it alone.
# Host and process measurements for the test tools (chore C47a): Windows has them in platform_windows.cpp, Linux in
# host_info_linux.cpp (procfs), macOS in host_info_macos.cpp (host_statistics, task_info, sysctl, libproc; MAC-RUN-007);
# other POSIX targets answer "not available". The no-follow open path (MAC-RUN-010): macOS nofollow_macos.cpp, every
# other target nofollow_passthrough.cpp (path unchanged). MG-2022 no-network launch: net_isolation_linux.cpp (seccomp),
# net_isolation_macos.cpp (sandbox-exec), every other target net_isolation_none.cpp.
if(WIN32)
    set(_mg_platform_impl platform/platform_windows.cpp platform/tree_runner_windows.cpp platform/nofollow_passthrough.cpp
        platform/net_isolation_none.cpp platform/file_identity_windows.cpp platform/stop_request_windows.cpp)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    set(_mg_platform_impl platform/platform_posix.cpp platform/named_lock_posix.cpp platform/process_life_posix.cpp platform/tree_runner_posix.cpp platform/host_info_linux.cpp
        platform/nofollow_passthrough.cpp platform/net_isolation_linux.cpp platform/file_identity_posix.cpp platform/stop_request_posix.cpp)
elseif(APPLE)
    set(_mg_platform_impl platform/platform_posix.cpp platform/named_lock_posix.cpp platform/process_life_posix.cpp platform/tree_runner_posix.cpp platform/host_info_macos.cpp
        platform/nofollow_macos.cpp platform/net_isolation_macos.cpp platform/file_identity_posix.cpp platform/stop_request_posix.cpp)
else()
    set(_mg_platform_impl platform/platform_posix.cpp platform/named_lock_posix.cpp platform/process_life_posix.cpp platform/tree_runner_posix.cpp platform/host_info_unavailable.cpp
        platform/nofollow_passthrough.cpp platform/net_isolation_none.cpp platform/file_identity_posix.cpp platform/stop_request_posix.cpp)
endif()
add_library(mg_platform STATIC platform/platform.cpp ${_mg_platform_impl}
    "${PROJECT_SOURCE_DIR}/include/midigenesis/core/platform.h" "${PROJECT_SOURCE_DIR}/include/midigenesis/core/file_identity.h"
    "${PROJECT_SOURCE_DIR}/include/midigenesis/core/stop_request.h")
target_include_directories(mg_platform PUBLIC
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)
target_compile_features(mg_platform PUBLIC cxx_std_20)
mg_apply_flags(mg_platform)  # GCC/Clang: -ffp-contract=off comes from mg_apply_flags (MG-983)
mg_core_warnings_fatal(mg_platform)

add_library(mg_core STATIC ${MG_CORE_SOURCES} ${MG_CORE_HEADERS})
add_library(MidiGenesis::core ALIAS mg_core)
target_link_libraries(mg_core PUBLIC mg_platform)

# MG-410 design tokens, MG-403 original icons and MG-598 IA catalogue, embedded into mg_core at configure time from the
# canonical resources tree (MG-1018: resources/MANIFEST.json; the module validates every row and digest before writing
# the generated sources and refuses a missing or changed resource). Editing a resource or the manifest re-runs configure.
include(MidiGenesisResources)
mg_embed_resources(TARGET mg_core MANIFEST "${PROJECT_SOURCE_DIR}/resources/MANIFEST.json"
                   OUT "${CMAKE_CURRENT_BINARY_DIR}/generated")
target_include_directories(mg_core PUBLIC
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)
target_compile_features(mg_core PUBLIC cxx_std_20)
target_compile_definitions(mg_core PUBLIC MIDIGENESIS_VERSION="${PROJECT_VERSION}")
mg_apply_flags(mg_core)
mg_core_warnings_fatal(mg_core)  # the units below read their options from mg_core
# RP-179 (C20): no fused multiply-add contraction in mg_core, so seeded floating-point generation (portable_math, the
# dynamical-system integrators) rounds identically on every compiler. MSVC /fp:precise does not contract by default;
# GCC and Clang get -ffp-contract=off on every target from mg_apply_flags (MG-983, governance.r7_fp_flags).
# Chore C18: portable_math.cpp is compiled with precise floating point in every configuration, so a build with
# CXXFLAGS=/fp:fast (the MG-769 fp-fast-probe) or -ffast-math still compiles it with binary64 evaluation
# (FLT_EVAL_METHOD 0) and no contraction. Source options follow CMAKE_CXX_FLAGS on the command line, so they win.
# In the default build (/fp:precise already) the object file is unchanged.
if(MSVC)
    set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/core/portable_math.cpp" PROPERTIES
        COMPILE_OPTIONS "/fp:precise")
else()
    set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/core/portable_math.cpp" PROPERTIES
        COMPILE_OPTIONS "-fno-fast-math;-ffp-contract=off")
endif()

# MG-645 (R6-003): build provenance. The header (compiler id and version, configured /fp flag, Qt flag) is generated at
# configure time and read only by src/core/build_provenance.cpp, which also gets the build type of the configuration
# being built ($<CONFIG>; multi-config generators decide it at build time).
# MG-4111: the source commit is taken at every build by mg_build_commit into build_commit.h, which is rewritten only when
# its bytes change; only build_provenance.cpp includes it, so a new commit compiles that one file.
include(MidiGenesisBuildProvenance)
mg_build_provenance_header("${CMAKE_CURRENT_BINARY_DIR}/generated")
target_include_directories(mg_core PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
set(_mg_commit_git "")
if(GIT_EXECUTABLE)
    set(_mg_commit_git "-DGIT_EXECUTABLE=${GIT_EXECUTABLE}")
endif()
add_custom_target(mg_build_commit
    COMMAND "${CMAKE_COMMAND}" ${_mg_commit_git} "-DMG_PROVENANCE_DIR=${PROJECT_SOURCE_DIR}"
            "-DMG_COMMIT_HEADER=${CMAKE_CURRENT_BINARY_DIR}/generated/midigenesis/build_commit.h"
            -P "${PROJECT_SOURCE_DIR}/cmake/MidiGenesisBuildProvenance.cmake"
    BYPRODUCTS "${CMAKE_CURRENT_BINARY_DIR}/generated/midigenesis/build_commit.h"
    COMMENT "MidiGenesis source commit (MG-4111)"
    VERBATIM)
# build_provenance.cpp is compiled in one of the OBJECT units, so each unit waits for the header (ordering only).
add_dependencies(mg_core mg_build_commit)
foreach(_unit IN LISTS MG_CORE_UNIT_TARGETS)
    add_dependencies(${_unit} mg_build_commit)
endforeach()
set_source_files_properties("${CMAKE_CURRENT_SOURCE_DIR}/core/build_provenance.cpp" PROPERTIES
    COMPILE_DEFINITIONS "MG_BUILD_TYPE=\"$<CONFIG>\"")

# MG-1029: the OBJECT units compile with mg_core's own include folders, definitions and options (read from mg_core at
# generate time, so later additions to mg_core reach them too) and the same language level and platform seam.
foreach(_unit IN LISTS MG_CORE_UNIT_TARGETS)
    target_include_directories(${_unit} PRIVATE $<TARGET_PROPERTY:mg_core,INCLUDE_DIRECTORIES>)
    target_compile_definitions(${_unit} PRIVATE $<TARGET_PROPERTY:mg_core,COMPILE_DEFINITIONS>)
    target_compile_options(${_unit} PRIVATE $<TARGET_PROPERTY:mg_core,COMPILE_OPTIONS>)
    target_compile_features(${_unit} PRIVATE cxx_std_20)
    target_link_libraries(${_unit} PRIVATE mg_platform)
endforeach()

add_executable(midigenesis cli/main.cpp cli/suggest.cpp cli/suggest_explain.cpp cli/events_cli.cpp cli/mgl_cli.cpp cli/judge_cli.cpp cli/factory_cli.cpp cli/nollm_cli.cpp cli/listen_cli.cpp cli/target_cli.cpp cli/adherence_cli.cpp cli/tension_rank_cli.cpp cli/seam_preview_cli.cpp cli/version_cli.cpp cli/recipes_cli.cpp cli/lanes_cli.cpp cli/chart_identity_cli.cpp cli/memory_cli.cpp cli/lifecycle_cli.cpp cli/revision_cli.cpp cli/factory_post_cli.cpp cli/brief_options.cpp cli/param_parse.cpp cli/factory_batch_cli.cpp cli/envelope_cli.cpp cli/review_stdio_cli.cpp cli/replies_cli.cpp)
# MG-3462: Windows passes the arguments as UTF-8 (as Linux and macOS do), so paths with any letters reach the
# core intact; the manifest also makes every narrow file-name conversion in the program read UTF-8.
if(MSVC)
    target_sources(midigenesis PRIVATE "${PROJECT_SOURCE_DIR}/cmake/utf8_arguments.manifest")
endif()
target_link_libraries(midigenesis PRIVATE mg_core)
mg_apply_flags(midigenesis)

# Optional experiment package. Normal CLI and library builds do not need Python.
find_program(MG_EXPERIMENT_PYTHON NAMES python3.12 python python3)
if(MG_EXPERIMENT_PYTHON)
    set(_experiment_files
        experiment.py review_queue.py queue_store.py queue_render.py queue_evidence.py
        deliver_review.py catalog_review.py chart_review.py review_audio.py
        review_evidence.py review_summary.py morph_stdio.py morph.py score_audit.py card.py accept.py coverage.py arm.py
        receipts.py)
    list(TRANSFORM _experiment_files PREPEND "${PROJECT_SOURCE_DIR}/scripts/experiments/review/")
    file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/experiment-python.txt"
        CONTENT "${MG_EXPERIMENT_PYTHON}\n")
    # The review package also needs mg_evidence (MG-3618), which the default build places in the same folder; a product
    # target never depends on a tools/ target (build.incremental_graph G1), so it is not listed here.
    add_custom_target(mg_offline_experiment
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different ${_experiment_files}
            "${CMAKE_CURRENT_BINARY_DIR}/experiment-python.txt" "$<TARGET_FILE_DIR:midigenesis>"
        DEPENDS midigenesis midigenesis_mcp midigenesis_studio_core
        VERBATIM)
endif()

# MG-182+: MCP tool service (toolservice layer, ADR 0005). Links the core only: no Qt, no sockets, no process launches
# (`mg_repo_check threat-model` surface policy). The stdio executable midigenesis_mcp is src/mcp/main.cpp.
# MG-1030: the tool modules sit in mcp/tools and the protocol in mcp/protocol; mcp/studio belongs to mg_studio_cli and is
# never listed here. Sorted by file name (the order of the former flat glob), so mg_mcp keeps its member order.
file(GLOB _mg_mcp_globbed CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/mcp/*.cpp"
     "${CMAKE_CURRENT_SOURCE_DIR}/mcp/tools/*.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/mcp/protocol/*.cpp")
list(FILTER _mg_mcp_globbed EXCLUDE REGEX "/mcp/main\\.cpp$")
set(_mg_mcp_byname "")
foreach(_f IN LISTS _mg_mcp_globbed)
    get_filename_component(_n "${_f}" NAME)
    list(APPEND _mg_mcp_byname "${_n}|${_f}")
endforeach()
list(SORT _mg_mcp_byname)
set(MG_MCP_SOURCES "")
foreach(_e IN LISTS _mg_mcp_byname)
    string(REGEX REPLACE "^[^|]*\\|" "" _f "${_e}")
    list(APPEND MG_MCP_SOURCES "${_f}")
endforeach()
file(GLOB MG_MCP_HEADERS CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/include/midigenesis/mcp/*.h")
add_library(mg_mcp STATIC ${MG_MCP_SOURCES} ${MG_MCP_HEADERS})
target_link_libraries(mg_mcp PUBLIC mg_core)
mg_apply_flags(mg_mcp)
add_executable(midigenesis_mcp mcp/main.cpp)
# MG-3462: Windows passes the arguments as UTF-8 (as Linux and macOS do), so paths with any letters reach the
# core intact; the manifest also makes every narrow file-name conversion in the program read UTF-8.
if(MSVC)
    target_sources(midigenesis_mcp PRIVATE "${PROJECT_SOURCE_DIR}/cmake/utf8_arguments.manifest")
endif()
target_link_libraries(midigenesis_mcp PRIVATE mg_mcp)
mg_apply_flags(midigenesis_mcp)

# MG-662 (R6-061): the studio command family core (Qt-free; links mg_core and mg_mcp only) and its Qt-free host
# midigenesis_studio_core, declared outside the Qt block so the core-only presets build and test it. midigenesis_ws
# reaches the same command table through src/cli_ws/studio_host.cpp; `midigenesis` keeps only its legacy commands.
# MG-1030: the studio sources live in src/cli/studio (moved 2026-12-10); src/cli stays on the include path for the
# legacy CLI headers (option_table.h) that src/cli_ws reaches through this target.
include("${CMAKE_CURRENT_SOURCE_DIR}/cli/studio/studio_sources.cmake")
add_library(mg_studio_cli STATIC ${MG_STUDIO_CLI_SOURCES} cli/studio/studio_core.h)
target_include_directories(mg_studio_cli PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/cli/studio" "${CMAKE_CURRENT_SOURCE_DIR}/cli")
target_link_libraries(mg_studio_cli PUBLIC mg_core mg_mcp)
mg_apply_flags(mg_studio_cli)
# MG-719: `studio bench run` names the build tree (the preset's folder name, never a path) in its report.
get_filename_component(_mg_build_preset "${CMAKE_BINARY_DIR}" NAME)
target_compile_definitions(mg_studio_cli PRIVATE "MG_BUILD_PRESET=\"${_mg_build_preset}\"")
# MG-3608: the receipts pin the probe Lua's sha256; only this script's receipts count (lead, 2026-12-16).
set(_mg_probe_lua "${PROJECT_SOURCE_DIR}/tools/daw/audibility_probe.lua")
file(SHA256 "${_mg_probe_lua}" _mg_probe_lua_sha)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${_mg_probe_lua}")
set_property(SOURCE cli/studio/studio_audibility.cpp APPEND PROPERTY COMPILE_DEFINITIONS
             "MG_AUDIBILITY_PROBE_LUA_SHA256=\"${_mg_probe_lua_sha}\"")
add_executable(midigenesis_studio_core cli/studio/studio_core_host_main.cpp)
target_link_libraries(midigenesis_studio_core PRIVATE mg_studio_cli mg_core)
mg_apply_flags(midigenesis_studio_core)

if(MIDIGENESIS_BUILD_QT)
    add_subdirectory(qt)
    add_subdirectory(workspace_qt)
    add_subdirectory(cli_ws)
    add_subdirectory(gui)
    add_subdirectory(visualhost)
endif()

# MG-009 contract: the composition core must never link Qt, AI runtimes or audio backends.
get_target_property(_mg_core_links mg_core LINK_LIBRARIES)
if(_mg_core_links AND _mg_core_links MATCHES "Qt|onnx|torch|fluidsynth|Multimedia")
    message(FATAL_ERROR "Architecture violation: mg_core links ${_mg_core_links}")
endif()
# B6 (owner 2026-12-03): the full link closure of mg_core (transitive, interface, imported and generator-expression
# links) must reach no Qt target and no network library. Deferred to the end of the top-level configure so links added
# from any directory are seen; worktree builds no longer configure the core tree, so this runs in the main tree too.
include(MidiGenesisQtFreeGuard)
cmake_language(DEFER DIRECTORY "${PROJECT_SOURCE_DIR}" CALL mg_assert_qt_free mg_core)
get_target_property(_mg_mcp_links mg_mcp LINK_LIBRARIES)
if(NOT _mg_mcp_links STREQUAL "mg_core")
    message(FATAL_ERROR "Architecture violation: mg_mcp must link only mg_core (got ${_mg_mcp_links})")
endif()
get_target_property(_mg_mcp_exe_links midigenesis_mcp LINK_LIBRARIES)
if(NOT _mg_mcp_exe_links STREQUAL "mg_mcp")
    message(FATAL_ERROR "Architecture violation: midigenesis_mcp must link only mg_mcp (got ${_mg_mcp_exe_links})")
endif()
get_target_property(_mg_cli_links midigenesis LINK_LIBRARIES)
if(NOT _mg_cli_links STREQUAL "mg_core")
    message(FATAL_ERROR "Architecture violation: CLI must link only mg_core (got ${_mg_cli_links})")
endif()
# MG-662: mg_studio_cli links only mg_core and mg_mcp; midigenesis_studio_core links exactly mg_studio_cli and mg_core.
get_target_property(_mg_studio_links mg_studio_cli LINK_LIBRARIES)
foreach(_lib IN LISTS _mg_studio_links)
    if(NOT _lib MATCHES "^(mg_core|mg_mcp)$")
        message(FATAL_ERROR "Architecture violation: mg_studio_cli may link only mg_core and mg_mcp (got ${_lib}) (MG-662)")
    endif()
endforeach()
get_target_property(_mg_studio_core_links midigenesis_studio_core LINK_LIBRARIES)
set(_mg_studio_core_sorted ${_mg_studio_core_links})
list(SORT _mg_studio_core_sorted)
if(NOT _mg_studio_core_sorted STREQUAL "mg_core;mg_studio_cli")
    message(FATAL_ERROR "Architecture violation: midigenesis_studio_core must link exactly mg_studio_cli and mg_core (got ${_mg_studio_core_links}) (MG-662)")
endif()
message(STATUS "MG-662 link check: mg_studio_cli -> ${_mg_studio_links}; midigenesis_studio_core -> ${_mg_studio_core_links}")
