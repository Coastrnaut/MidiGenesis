# mg_repo_check: one Qt-free C++20 program that hosts the repository checks as subcommands (MG-836).
# A check is one source file in checks/ that registers its own subcommand (MG_REPO_CHECK in repo_check.h), so a new
# batch adds files and edits no shared list. Re-run `cmake --preset ...` after adding a check (glob; regeneration is
# suppressed in the presets). Links mg_core only for its Qt-free JSON reader (include/midigenesis/core/json.h).
file(GLOB MG_REPO_CHECK_CHECKS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/checks/*.cpp")
# MG-988: the offline probe's platform layer is one file per host (offline_probe_os_windows.cpp or _posix.cpp).
list(FILTER MG_REPO_CHECK_CHECKS EXCLUDE REGEX "/offline_probe_os_(windows|posix)\\.cpp$")
# MG-915: the layer is a small library so mg_evidence_poll (tools/evidence/poll) reuses its table reader and process
# start; it links nothing but the system libraries below.
if(WIN32)
    add_library(mg_offline_os STATIC "${CMAKE_CURRENT_SOURCE_DIR}/checks/offline_probe_os_windows.cpp")
else()
    add_library(mg_offline_os STATIC "${CMAKE_CURRENT_SOURCE_DIR}/checks/offline_probe_os_posix.cpp")
endif()
target_include_directories(mg_offline_os PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/checks")
target_compile_features(mg_offline_os PUBLIC cxx_std_20)
mg_apply_flags(mg_offline_os)
list(SORT MG_REPO_CHECK_CHECKS)
add_executable(mg_repo_check
    main.cpp
    helpers/registry.cpp
    helpers/paths.cpp
    helpers/files.cpp
    helpers/markdown.cpp
    helpers/report.cpp
    helpers/selftest.cpp
    helpers/ctest_json.cpp
    ${MG_REPO_CHECK_CHECKS})
target_include_directories(mg_repo_check PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
# MG-3448: Windows passes the arguments as UTF-8, as the other platforms do, so `search` finds non-English text
# (the manifest is shared with midigenesis, midigenesis_mcp and midigenesis_visualhost since MG-3462).
if(MSVC)
    target_sources(mg_repo_check PRIVATE "${PROJECT_SOURCE_DIR}/cmake/utf8_arguments.manifest")
endif()
# MG-867: the Round 6 migration audit (checks/migration_audit.cpp) uses the ordered Python-semantics JSON, the
# round6_bootstrap ports and the in-process ledger validator of mg_ledger_lib (tools/ledger; Qt-free, no process start
# on that path). Link only: its headers are included as "ledger/<name>.h" from tools/, because its include folder holds a
# process.h that would shadow the CRT <process.h> (needed by <thread>).
target_link_libraries(mg_repo_check PRIVATE mg_core $<LINK_ONLY:mg_ledger_lib>)
target_include_directories(mg_repo_check PRIVATE "${PROJECT_SOURCE_DIR}/tools")
mg_apply_flags(mg_repo_check)
# MG-857, MG-988: the offline probe's platform layer (checks/offline_probe_os_windows.cpp, allowlisted) reads
# the Windows connection tables and runs a loopback proxy sink; off Windows checks/offline_probe_os_posix.cpp reads /proc.
target_link_libraries(mg_repo_check PRIVATE mg_offline_os)
if(WIN32)
    target_link_libraries(mg_offline_os PUBLIC iphlpapi ws2_32)
endif()
# MG-862: the DAW report comparers (checks/daw_reports.cpp) read MIDI with the independent SMF reader of the
# file-format oracles (MG-861), never mg_core's reader; both sources are standard C++ only.
target_sources(mg_repo_check PRIVATE
    "${PROJECT_SOURCE_DIR}/tests/oracles/fileformat/smf.cpp")
# MG-1026: the oracle SHA-256 is no longer compiled into the checker; every checker hash uses mg_core's sha256Hex
# (governance.r8_oracle_contamination keeps oracle sources out of tool and product builds; smf.cpp is its one exception).
