# MG-662 (R6-061): sources of the Qt-free studio command library mg_studio_cli. Collects exactly src/cli/studio/studio_*.cpp
# (MG-1030 cli/studio cluster, moved 2026-12-10),
# so a later feature adds one studio_<name>.cpp without a CMake edit (a handler named otherwise is not built). The host
# executable's main (studio_core_host_main.cpp) is excluded explicitly; it belongs to midigenesis_studio_core.
file(GLOB MG_STUDIO_CLI_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/studio_*.cpp")
list(FILTER MG_STUDIO_CLI_SOURCES EXCLUDE REGEX "/studio_core_host_main\.cpp$")
# MG-692: studio commands that read the tool registries live in the tool-service layer directory src/mcp/studio
# (they include midigenesis/mcp/ headers, which rule cli-core-only keeps out of src/cli); mg_studio_cli links mg_mcp
# (ADR 0006 note). The mg_mcp glob (src/mcp/*.cpp) does not descend into this folder.
file(GLOB _mg_studio_mcp_sources CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/../../mcp/studio/studio_*.cpp")
list(APPEND MG_STUDIO_CLI_SOURCES ${_mg_studio_mcp_sources})
list(SORT MG_STUDIO_CLI_SOURCES)
