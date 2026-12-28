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
#
# Qt code generation (MG-639): qt_standard_project_setup() turns AUTOMOC/AUTOUIC on for every target, and each target
# with it gets two extra helper projects (<name>_autogen, <name>_autogen_timestamp_deps) with the Visual Studio
# generator. A test program therefore starts with AUTOMOC, AUTOUIC and AUTORCC OFF; a program that needs moc asks for
# it after mg_test_program, e.g. set_target_properties(<name> PROPERTIES AUTOMOC ON) (mg_add_qtest does). Programs
# without Qt and the runners never get code generation. mg_finalize_test_runners() refuses a Qt program without AUTOMOC
# whose sources or same-name headers contain a meta-object macro or include a generated moc/ui file.

set(MG_TEST_RUNNERS mg_core_tests mg_qt_tests mg_studio_tests)
set(MG_TEST_SUPPORT_DIR "${CMAKE_CURRENT_LIST_DIR}/../support")
get_filename_component(MG_TEST_SUPPORT_DIR "${MG_TEST_SUPPORT_DIR}" ABSOLUTE)

function(mg_test_program runner name)
    if(NOT runner IN_LIST MG_TEST_RUNNERS)
        message(FATAL_ERROR "mg_test_program(${runner} ${name}): runner must be one of ${MG_TEST_RUNNERS}")
    endif()
    add_library(${name} OBJECT ${ARGN})
    set_target_properties(${name} PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
    target_include_directories(${name} PRIVATE "${MG_TEST_SUPPORT_DIR}")
    set_property(TARGET ${name} PROPERTY MG_TEST_RUNNER ${runner})
    set_property(GLOBAL APPEND PROPERTY MG_TEST_PROGRAMS_${runner} ${name})
endfunction()

# Sets <out_var> TRUE when one of <sources> (relative to <base_dir>) or the same-name header of a source file contains a
# Qt meta-object macro or includes a generated moc/ui file, i.e. needs AUTOMOC/AUTOUIC; <where_var> names that file.
# Generator expressions and missing files are skipped. Used by mg_finalize_test_runners() and build.autogen_guard.
function(mg_sources_need_autogen out_var where_var base_dir)
    set(re [=[Q_OBJECT|Q_GADGET|Q_NAMESPACE|Q_PLUGIN_METADATA|include[ ]*["<](moc_[^">]*|[^">]*\.moc|ui_[^">]*\.h)[">]]=])
    foreach(src IN LISTS ARGN)
        if(src MATCHES "\\$<")
            continue()
        endif()
        if(IS_ABSOLUTE "${src}")
            set(path "${src}")
        else()
            set(path "${base_dir}/${src}")
        endif()
        set(candidates "${path}")
        if(path MATCHES "\\.(cpp|cc|cxx|c)$")
            get_filename_component(dir "${path}" DIRECTORY)
            get_filename_component(stem "${path}" NAME_WE)
            list(APPEND candidates "${dir}/${stem}.h" "${dir}/${stem}.hpp" "${dir}/${stem}.hxx")
        endif()
        foreach(c IN LISTS candidates)
            if(EXISTS "${c}" AND NOT IS_DIRECTORY "${c}")
                file(STRINGS "${c}" hits REGEX "${re}" LIMIT_COUNT 1)
                if(hits)
                    set(${out_var} TRUE PARENT_SCOPE)
                    set(${where_var} "${c}" PARENT_SCOPE)
                    return()
                endif()
            endif()
        endforeach()
    endforeach()
    set(${out_var} FALSE PARENT_SCOPE)
    set(${where_var} "" PARENT_SCOPE)
endfunction()

# 0 = no Qt, 1 = Qt without Widgets, 2 = Qt Widgets (direct and interface link dependencies of project targets).
# The link-closure walk is shared with the Qt-free core guard (cmake/MidiGenesisQtFreeGuard.cmake, B6).
include("${CMAKE_CURRENT_LIST_DIR}/../../cmake/MidiGenesisQtFreeGuard.cmake")

function(_mg_test_qt_level target out_var)
    set(level 0)
    mg_link_closure(${target} deps)
    foreach(d IN LISTS deps)
        if(d MATCHES "^Qt6?::Widgets$")
            set(level 2)
        elseif(d MATCHES "^Qt6?::" AND level LESS 1)
            set(level 1)
        endif()
    endforeach()
    set(${out_var} ${level} PARENT_SCOPE)
endfunction()

function(mg_finalize_test_runners)
    # Qt plugins folder of the configured kit (QT6_INSTALL_PLUGINS relative to the kit prefix), compiled into the Qt
    # runners for a direct run without QT_PLUGIN_PATH.
    set(MG_QT_PLUGINS_DIR "")
    if(MG_QT_PREFIX)
        set(_plugins_rel plugins)
        if(QT6_INSTALL_PLUGINS)
            set(_plugins_rel "${QT6_INSTALL_PLUGINS}")
        endif()
        get_filename_component(MG_QT_PLUGINS_DIR "${MG_QT_PREFIX}/${_plugins_rel}" ABSOLUTE)
    endif()
    set(max_level 0)
    foreach(runner IN LISTS MG_TEST_RUNNERS)
        get_property(programs GLOBAL PROPERTY MG_TEST_PROGRAMS_${runner})
        if(programs)
            set(link_opts "")
            foreach(p IN LISTS programs)
                # MG-1081: the paid-run client is the separate executable mg_real_run, never a test program.
                if(p STREQUAL "real_validation" OR p STREQUAL "mg_real_run")
                    message(FATAL_ERROR "Test program ${p} in ${runner}: the paid-run client (paid program) is never a program "
                                        "of a test runner; it is the executable mg_real_run (MG-1081)")
                endif()
                _mg_test_qt_level(${p} level)
                if(level GREATER max_level)
                    list(GET MG_TEST_RUNNERS ${level} needed)
                    message(FATAL_ERROR "Test program ${p} is declared in ${runner} but links ${needed} dependencies "
                                        "(Qt for mg_qt_tests, Qt Widgets for mg_studio_tests): use mg_test_program(${needed} ${p} ...)")
                endif()
                if(level EQUAL 0)
                    # No Qt: moc/uic/rcc can have nothing to do (MG-639).
                    set_target_properties(${p} PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
                else()
                    get_target_property(automoc ${p} AUTOMOC)
                    if(NOT automoc)
                        get_target_property(srcs ${p} SOURCES)
                        get_target_property(srcdir ${p} SOURCE_DIR)
                        mg_sources_need_autogen(need where "${srcdir}" ${srcs})
                        if(need)
                            message(FATAL_ERROR "Test program ${p} (${runner}) needs Qt code generation (meta-object macro or "
                                                "generated include in ${where}) but AUTOMOC is OFF: add "
                                                "set_target_properties(${p} PROPERTIES AUTOMOC ON)")
                        endif()
                    endif()
                endif()
                get_target_property(opts ${p} MG_TEST_LINK_OPTIONS)
                if(opts)
                    list(APPEND link_opts ${opts})
                endif()
            endforeach()
            add_executable(${runner} "${MG_TEST_SUPPORT_DIR}/mg_test_runner_main.cpp")
            # The runner's own source has no meta-object code; each program's moc output is in its object library.
            set_target_properties(${runner} PROPERTIES AUTOMOC OFF AUTOUIC OFF AUTORCC OFF)
            target_include_directories(${runner} PRIVATE "${MG_TEST_SUPPORT_DIR}")
            target_link_libraries(${runner} PRIVATE ${programs})
            mg_apply_flags(${runner})
            # Headless start (tests/support/mg_headless.h): a Qt runner run directly from a shell uses the offscreen
            # platform and the configured Qt plugins folder when QT_QPA_PLATFORM / QT_PLUGIN_PATH are unset, and
            # reports a fatal Qt error on stderr instead of a dialog (governance.qt_tests_headless).
            if(NOT runner STREQUAL "mg_core_tests")
                target_link_libraries(${runner} PRIVATE Qt6::Core mg_qtsupport)  # MG-5234: the test documents folder
                target_compile_definitions(${runner} PRIVATE MG_TEST_RUNNER_QT=1)
                if(MG_QT_PLUGINS_DIR)
                    target_compile_definitions(${runner} PRIVATE "MG_QT_PLUGINS_DIR=\"${MG_QT_PLUGINS_DIR}\"")
                endif()
            endif()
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
