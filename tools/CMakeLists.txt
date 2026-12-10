# Development tools built with the normal presets and never installed (MG-836, R6-260; MG-837, R6-261).
# Portable rule (owner 2026-12-04): standard C++20 plus CMake and CTest only; no Windows-only headers or calls.
add_subdirectory(repo_check)
add_subdirectory(ledger)
# MG-860 (R6-285): MusicXML schema validator on libxml2 (built only when libxml2 is installed; tests skip otherwise).
add_subdirectory(musicxml_xsd)
# Chore C6: mg_job_run, the kill-on-close job runner of cmake/build_token.cmake (Win32 job object, documented exception
# in the tooling-portable allowlist).
add_subdirectory(job_run)
# MG-906 (Round 7 G1): mg_evidence, the Qt-free, network-free evidence tool (tools/evidence/CMakeLists.txt).
# MG-1013: behind MIDIGENESIS_BUILD_RESEARCH_TOOLS (default ON).
if(MIDIGENESIS_BUILD_RESEARCH_TOOLS)
    add_subdirectory(evidence)
endif()
