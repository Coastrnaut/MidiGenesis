# Qt service layer: optional local LLM client, SQLite library, audio playback. Never linked by mg_core.
file(GLOB MG_QT_SOURCES CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")
file(GLOB MG_QT_HEADERS CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/include/midigenesis/qt/*.h")
add_library(mg_qtsupport STATIC ${MG_QT_SOURCES} ${MG_QT_HEADERS})
target_link_libraries(mg_qtsupport PUBLIC mg_core Qt6::Core Qt6::Network Qt6::Sql Qt6::Multimedia Qt6::Concurrent)
set_target_properties(mg_qtsupport PROPERTIES AUTOMOC ON)
mg_apply_flags(mg_qtsupport)
# MG-169: Windows Credential Manager (CredReadW/CredWriteW/CredDeleteW) lives in Advapi32.
if(WIN32)
    target_link_libraries(mg_qtsupport PRIVATE Advapi32)
    # MG-180: Windows data protection (CryptProtectData/CryptUnprotectData) for encrypted session audits.
    target_link_libraries(mg_qtsupport PRIVATE Crypt32)
    # MG-521/523: native MIDI 1.0 input/output (midiIn*/midiOut*, mmeapi.h) in the Windows SDK.
    target_link_libraries(mg_qtsupport PRIVATE Winmm)
endif()
# MG-989: Linux keeps API keys in the freedesktop Secret Service over the session D-Bus (src/qt/secret_service_dbus.cpp).
# Optional: without Qt D-Bus the store answers "unavailable" and refuses to save keys (never a plain-text fallback).
if(UNIX AND NOT APPLE)
    find_package(Qt6 QUIET COMPONENTS DBus)
    if(TARGET Qt6::DBus)
        target_link_libraries(mg_qtsupport PRIVATE Qt6::DBus)
        target_compile_definitions(mg_qtsupport PRIVATE MG_HAVE_QTDBUS=1)
    endif()
endif()
# docs/lab/macos.md MAC-SEC-001: macOS keeps API keys in the Keychain (src/qt/credentials_keychain.cpp).
if(APPLE)
    target_link_libraries(mg_qtsupport PRIVATE "-framework Security" "-framework CoreFoundation")
endif()
# MG-990: the optional FluidSynth and libprojectM loaders use dlopen on Linux (src/qt/native_library.cpp).
if(UNIX)
    target_link_libraries(mg_qtsupport PRIVATE ${CMAKE_DL_LIBS})
endif()
