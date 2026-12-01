# MG-323: workspace storage adapter (ADR R3-0001 decision B). Qt Core + Qt Sql only (QSQLITE with the SQLite bundled in
# the pinned Qt distribution): no Qt Network, no Widgets, no provider code. mg_core stays Qt-free.
file(GLOB MG_WORKSPACE_QT_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
file(GLOB MG_WORKSPACE_QT_HEADERS CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/include/midigenesis/workspace_qt/*.h")
add_library(mg_workspace_qt STATIC ${MG_WORKSPACE_QT_SOURCES} ${MG_WORKSPACE_QT_HEADERS})
target_link_libraries(mg_workspace_qt PUBLIC mg_core Qt6::Core Qt6::Sql)
mg_apply_flags(mg_workspace_qt)

get_target_property(_mg_wsqt_links mg_workspace_qt LINK_LIBRARIES)
foreach(_lib IN LISTS _mg_wsqt_links)
    if(NOT _lib MATCHES "^(mg_core|Qt6::Core|Qt6::Sql)$")
        message(FATAL_ERROR "Architecture violation: mg_workspace_qt may link only mg_core, Qt6::Core and Qt6::Sql (got ${_lib})")
    endif()
endforeach()
