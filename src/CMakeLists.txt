# Module boundaries (MG-009):
#   mg_core      : core, midi, theory, generators, analysis, evolution, export, mgl, orchestration, workspace (pure C++20, NO Qt)
#   midigenesis  : CLI executable, links mg_core only
#   mg_qtsupport : Qt Core/Network/Sql/Multimedia services (AI client, library DB, playback)
#   midigenesis_studio : Qt Widgets GUI, links mg_qtsupport + mg_core
set(MG_CORE_MODULES core midi theory generators ai analysis evolution export mgl orchestration workspace)
set(MG_CORE_SOURCES "")
foreach(mod IN LISTS MG_CORE_MODULES)
    file(GLOB _src CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/${mod}/*.cpp")
    list(APPEND MG_CORE_SOURCES ${_src})
endforeach()
file(GLOB_RECURSE MG_CORE_HEADERS CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/include/midigenesis/*.h")
list(FILTER MG_CORE_HEADERS EXCLUDE REGEX "/(qt|gui|workspace_qt)/")

# MG-319: workspace schema migrations embedded as byte arrays (no runtime schema file reads).
include(MidiGenesisWorkspaceSchema)
mg_embed_workspace_schema(MG_WORKSPACE_SCHEMA_SOURCE)
list(APPEND MG_CORE_SOURCES "${MG_WORKSPACE_SCHEMA_SOURCE}")
add_library(mg_core STATIC ${MG_CORE_SOURCES} ${MG_CORE_HEADERS})
add_library(MidiGenesis::core ALIAS mg_core)
target_include_directories(mg_core PUBLIC
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)
target_compile_features(mg_core PUBLIC cxx_std_20)
target_compile_definitions(mg_core PUBLIC MIDIGENESIS_VERSION="${PROJECT_VERSION}")
mg_apply_flags(mg_core)

add_executable(midigenesis cli/main.cpp cli/mgl_cli.cpp)
target_link_libraries(midigenesis PRIVATE mg_core)
mg_apply_flags(midigenesis)

# MG-182+: MCP tool service (toolservice layer, ADR 0005). Links the core only: no Qt, no sockets, no process launches
# (scripts/threat_check.py surface policy). The stdio executable midigenesis_mcp is src/mcp/main.cpp.
file(GLOB MG_MCP_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/mcp/*.cpp")
list(FILTER MG_MCP_SOURCES EXCLUDE REGEX "/main\\.cpp$")
file(GLOB MG_MCP_HEADERS CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/include/midigenesis/mcp/*.h")
add_library(mg_mcp STATIC ${MG_MCP_SOURCES} ${MG_MCP_HEADERS})
target_link_libraries(mg_mcp PUBLIC mg_core)
mg_apply_flags(mg_mcp)
add_executable(midigenesis_mcp mcp/main.cpp)
target_link_libraries(midigenesis_mcp PRIVATE mg_mcp)
mg_apply_flags(midigenesis_mcp)

if(MIDIGENESIS_BUILD_QT)
    add_subdirectory(qt)
    add_subdirectory(workspace_qt)
    add_subdirectory(gui)
    add_subdirectory(visualhost)
endif()

# MG-009 contract: the composition core must never link Qt, AI runtimes or audio backends.
get_target_property(_mg_core_links mg_core LINK_LIBRARIES)
if(_mg_core_links AND _mg_core_links MATCHES "Qt|onnx|torch|fluidsynth|Multimedia")
    message(FATAL_ERROR "Architecture violation: mg_core links ${_mg_core_links}")
endif()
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
