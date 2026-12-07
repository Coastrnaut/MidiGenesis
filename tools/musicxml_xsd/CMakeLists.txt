# mg_musicxml_xsd: MusicXML 4.0 schema validator on libxml2 (MG-860, R6-285). Development tool, never installed.
# libxml2 (MIT) is a test-time dependency found with find_package(LibXml2) only: the build never downloads or installs
# it and the package never ships it (docs/licenses). Without a usable libxml2 the program is not built and the MusicXML
# schema tests are registered as skips with the reason below (SKIP_RETURN_CODE 77), never as passes.
find_package(LibXml2 QUIET)
set(_mg860_reason "")
if(NOT LibXml2_FOUND AND NOT MSVC)
    set(_mg860_reason "libxml2 not found by find_package(LibXml2) at configure time (test-time dependency, never downloaded; install the libxml2 development package, for example libxml2-dev, to run the MusicXML schema validation)")
elseif(NOT LibXml2_FOUND)
    set(_mg860_reason "libxml2 not found by find_package(LibXml2) at configure time (test-time dependency, never downloaded; install an MSVC build of libxml2 and add it to CMAKE_PREFIX_PATH to run the MusicXML schema validation)")
elseif(MSVC AND LIBXML2_LIBRARY MATCHES "\.a$")
    set(_mg860_reason "libxml2 found at ${LIBXML2_LIBRARY} is a MinGW build that the MSVC toolchain cannot link (install an MSVC build of libxml2 to run the MusicXML schema validation)")
endif()
if(_mg860_reason STREQUAL "")
    add_executable(mg_musicxml_xsd musicxml_xsd.cpp)
    target_link_libraries(mg_musicxml_xsd PRIVATE LibXml2::LibXml2)
    mg_apply_flags(mg_musicxml_xsd)
    if(MSVC)
        # libxml2 marks some loader and error-handler functions deprecated in newer releases; they still work.
        target_compile_options(mg_musicxml_xsd PRIVATE /wd4996)
    endif()
    # A shared libxml2 keeps its DLL in <prefix>/bin; put it next to the program so the tests can start it.
    get_filename_component(_mg860_libdir "${LIBXML2_LIBRARY}" DIRECTORY)
    file(GLOB _mg860_dlls "${_mg860_libdir}/../bin/libxml2*.dll")
    foreach(_dll IN LISTS _mg860_dlls)
        add_custom_command(TARGET mg_musicxml_xsd POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different "${_dll}" "$<TARGET_FILE_DIR:mg_musicxml_xsd>")
    endforeach()
    message(STATUS "MidiGenesis: MusicXML schema validator mg_musicxml_xsd uses libxml2 ${LIBXML2_VERSION_STRING} (${LIBXML2_LIBRARY})")
else()
    message(STATUS "MidiGenesis: MusicXML schema tests will be skipped: ${_mg860_reason}")
endif()
set_property(GLOBAL PROPERTY MG_MUSICXML_XSD_SKIP_REASON "${_mg860_reason}")
