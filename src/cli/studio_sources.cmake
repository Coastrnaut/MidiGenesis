# MG-662 (R6-061): sources of the Qt-free studio command library mg_studio_cli. Collects exactly src/cli/studio_*.cpp,
# so a later feature adds one studio_<name>.cpp without a CMake edit (a handler named otherwise is not built). The host
# executable's main (studio_core_host_main.cpp) is excluded explicitly; it belongs to midigenesis_studio_core.
file(GLOB MG_STUDIO_CLI_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_LIST_DIR}/studio_*.cpp")
list(FILTER MG_STUDIO_CLI_SOURCES EXCLUDE REGEX "/studio_core_host_main\.cpp$")
list(SORT MG_STUDIO_CLI_SOURCES)
