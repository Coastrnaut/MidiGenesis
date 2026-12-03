# Qt code generation only where Qt is linked (MG-639).
#
# qt_standard_project_setup() turns AUTOMOC and AUTOUIC on for every target in the tree, including targets that never
# link Qt (mg_core, mg_mcp, the CLI, the MCP server, test helpers). Each such target still gets an AUTOGEN step and,
# with the Visual Studio generators, two helper projects (<target>_autogen, <target>_autogen_timestamp_deps); the
# AUTOGEN step of mg_core scans its sources on every build. A target that links no Qt library has no meta-object code
# that could link, so turning its code generation off changes nothing in its output.
#
# mg_disable_autogen_without_qt() (called at the end of the top-level CMakeLists.txt) visits every build-system
# target and turns AUTOMOC/AUTOUIC/AUTORCC off for those whose direct or transitive link libraries (including interface
# links and generator expressions, matched as text) mention no Qt target. It is conservative: any mention of a Qt
# target keeps the target's settings unchanged.

function(_mg_target_links_qt target out_var)
    set(found FALSE)
    set(stack ${target})
    set(seen "")
    while(stack AND NOT found)
        list(POP_BACK stack t)
        if(t IN_LIST seen)
            continue()
        endif()
        list(APPEND seen ${t})
        foreach(prop LINK_LIBRARIES INTERFACE_LINK_LIBRARIES)
            get_target_property(deps ${t} ${prop})
            if(NOT deps)
                continue()
            endif()
            foreach(d IN LISTS deps)
                if(d MATCHES "Qt[0-9]*::|Qt[0-9]+[A-Z]")
                    set(found TRUE)
                    break()
                endif()
                string(REGEX REPLACE "^\\$<LINK_ONLY:(.*)>$" "\\1" d "${d}")
                if(TARGET "${d}")
                    get_target_property(imported "${d}" IMPORTED)
                    if(NOT imported)
                        list(APPEND stack "${d}")
                    endif()
                endif()
            endforeach()
        endforeach()
    endwhile()
    set(${out_var} ${found} PARENT_SCOPE)
endfunction()

function(_mg_collect_targets dir out_var)
    get_property(targets DIRECTORY "${dir}" PROPERTY BUILDSYSTEM_TARGETS)
    get_property(subdirs DIRECTORY "${dir}" PROPERTY SUBDIRECTORIES)
    foreach(sub IN LISTS subdirs)
        _mg_collect_targets("${sub}" sub_targets)
        list(APPEND targets ${sub_targets})
    endforeach()
    set(${out_var} ${targets} PARENT_SCOPE)
endfunction()

function(mg_disable_autogen_without_qt)
    _mg_collect_targets("${CMAKE_SOURCE_DIR}" targets)
    set(count 0)
    foreach(t IN LISTS targets)
        get_target_property(type ${t} TYPE)
        if(type STREQUAL "INTERFACE_LIBRARY" OR type STREQUAL "UTILITY")
            continue()
        endif()
        get_target_property(automoc ${t} AUTOMOC)
        get_target_property(autouic ${t} AUTOUIC)
        get_target_property(autorcc ${t} AUTORCC)
        if(NOT automoc AND NOT autouic AND NOT autorcc)
            continue()
        endif()
        _mg_target_links_qt(${t} links_qt)
        if(NOT links_qt)
            set_target_properties(${t} PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
            math(EXPR count "${count} + 1")
        endif()
    endforeach()
    message(STATUS "MidiGenesis: Qt code generation turned off for ${count} targets that link no Qt")
endfunction()
