# Consolidated test runners.
#
# All test and check programs under tests/ are linked into three runner executables instead of one executable each:
#   mg_core_tests   - programs without Qt (the only runner of the Qt-free core presets)
#   mg_qt_tests     - programs using Qt Core/Gui/Network/Sql/Multimedia, no Widgets
#   mg_studio_tests - programs using Qt Widgets
#
# Declare a program with mg_test_program(<runner> <name> <sources>...). It is compiled as an OBJECT library <name>,
# so target_link_libraries, target_compile_definitions, mg_apply_flags and AUTOMOC are applied to <name> as usual and
# only to its own sources. Its entry point is MG_TEST_MAIN(<name>) / MG_TEST_MAIN_ARGS / MG_QTEST_MAIN (see
# tests/support/mg_test_main.h) instead of main(). Run it as `<runner> <name> [args...]`, e.g.
#   add_test(NAME core.foo COMMAND mg_core_tests foo_check)
#   "-DEXE=$<TARGET_FILE:mg_core_tests>" "-DPROGRAM=regression_tool"
# mg_finalize_test_runners() (end of tests/CMakeLists.txt) creates the runners and refuses a program whose links do
# not fit its runner (Qt in mg_core_tests, Widgets in mg_qt_tests).

set(MG_TEST_RUNNERS mg_core_tests mg_qt_tests mg_studio_tests)
set(MG_TEST_SUPPORT_DIR "${CMAKE_CURRENT_LIST_DIR}/../support")
get_filename_component(MG_TEST_SUPPORT_DIR "${MG_TEST_SUPPORT_DIR}" ABSOLUTE)

function(mg_test_program runner name)
    if(NOT runner IN_LIST MG_TEST_RUNNERS)
        message(FATAL_ERROR "mg_test_program(${runner} ${name}): runner must be one of ${MG_TEST_RUNNERS}")
    endif()
    add_library(${name} OBJECT ${ARGN})
    target_include_directories(${name} PRIVATE "${MG_TEST_SUPPORT_DIR}")
    set_property(TARGET ${name} PROPERTY MG_TEST_RUNNER ${runner})
    set_property(GLOBAL APPEND PROPERTY MG_TEST_PROGRAMS_${runner} ${name})
endfunction()

# 0 = no Qt, 1 = Qt without Widgets, 2 = Qt Widgets (direct and interface link dependencies of project targets).
function(_mg_test_qt_level target out_var)
    set(level 0)
    set(stack ${target})
    set(seen "")
    while(stack)
        list(POP_BACK stack t)
        if(t IN_LIST seen)
            continue()
        endif()
        list(APPEND seen ${t})
        set(deps "")
        foreach(prop LINK_LIBRARIES INTERFACE_LINK_LIBRARIES)
            get_target_property(v ${t} ${prop})
            if(v)
                list(APPEND deps ${v})
            endif()
        endforeach()
        foreach(d IN LISTS deps)
            string(REGEX REPLACE "^\\$<LINK_ONLY:(.*)>$" "\\1" d "${d}")
            if(d MATCHES "^Qt6?::Widgets$")
                set(level 2)
            elseif(d MATCHES "^Qt6?::" AND level LESS 1)
                set(level 1)
            endif()
            if(TARGET ${d})
                get_target_property(imported ${d} IMPORTED)
                if(NOT imported)
                    list(APPEND stack ${d})
                endif()
            endif()
        endforeach()
    endwhile()
    set(${out_var} ${level} PARENT_SCOPE)
endfunction()

function(mg_finalize_test_runners)
    set(max_level 0)
    foreach(runner IN LISTS MG_TEST_RUNNERS)
        get_property(programs GLOBAL PROPERTY MG_TEST_PROGRAMS_${runner})
        if(programs)
            set(link_opts "")
            foreach(p IN LISTS programs)
                _mg_test_qt_level(${p} level)
                if(level GREATER max_level)
                    list(GET MG_TEST_RUNNERS ${level} needed)
                    message(FATAL_ERROR "Test program ${p} is declared in ${runner} but links ${needed} dependencies "
                                        "(Qt for mg_qt_tests, Qt Widgets for mg_studio_tests): use mg_test_program(${needed} ${p} ...)")
                endif()
                get_target_property(opts ${p} MG_TEST_LINK_OPTIONS)
                if(opts)
                    list(APPEND link_opts ${opts})
                endif()
            endforeach()
            add_executable(${runner} "${MG_TEST_SUPPORT_DIR}/mg_test_runner_main.cpp")
            target_include_directories(${runner} PRIVATE "${MG_TEST_SUPPORT_DIR}")
            target_link_libraries(${runner} PRIVATE ${programs})
            mg_apply_flags(${runner})
            if(link_opts)
                list(REMOVE_DUPLICATES link_opts)
                target_link_options(${runner} PRIVATE ${link_opts})
            endif()
            list(LENGTH programs count)
            message(STATUS "MidiGenesis: test runner ${runner} holds ${count} test programs")
        endif()
        math(EXPR max_level "${max_level} + 1")
    endforeach()
    # A runner loads the Qt DLLs of all its programs, so every test (also one whose program uses no Qt, or a script
    # that starts a runner) gets the Qt bin directory on PATH. The build tree does not deploy Qt DLLs.
    if(MG_QT_BIN_DIR)
        get_property(tests DIRECTORY PROPERTY TESTS)
        if(tests)
            set_property(TEST ${tests} APPEND PROPERTY ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${MG_QT_BIN_DIR}")
        endif()
    endif()
    # Qt programs start Qt-free helper programs (mock workers, crash children) and the sample extension.
    foreach(runner mg_qt_tests mg_studio_tests)
        if(TARGET ${runner})
            add_dependencies(${runner} mg_core_tests sample_extension)
        endif()
    endforeach()
endfunction()
