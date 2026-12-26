# Share compiled product code between build folders (opt-in, MIDIGENESIS_SCCACHE_SHARED, default OFF).
#
# Why: with its normal settings sccache keys a file by the worktree's absolute path, so a file compiled in slot-1 is
# compiled again in slot-2. A second sccache server (cmake/shared_cache_settings.cmake) keys by the fully preprocessed
# text instead, which is the same in every worktree unless the code really contains the folder.
#
# Only Release objects of targets under src/ and tools/ use it. Tests, Debug objects and every checkout that
# cmake/shared_cache_settings.cmake does not name keep the normal launcher, server and cache, unchanged.
#
# The preprocessor leaves two words as they are: source_location and __builtin_FILE. The compiler fills in the folder
# afterwards, so sccache cannot see it and would hand out another folder's path (measured 2026-12-12). A target that
# uses one is not shared; a header that uses one stops all sharing. CTest build.shared_cache also fails on them, so an
# edit made after the last configure is caught. __FILE__, assert and path definitions need no check: they are expanded.
# Qt's qproperty.h uses source_location inside its property bindings, so the words that create a binding count too.
#
# Nothing here starts or runs sccache.

include("${CMAKE_CURRENT_LIST_DIR}/shared_cache_settings.cmake")
option(MIDIGENESIS_SCCACHE_SHARED "Share Release objects of src/ and tools/ between build folders (needs MIDIGENESIS_SCCACHE)" OFF)

set(MG_SHARED_CACHE_WORDS source_location __builtin_FILE setBinding makePropertyBinding makeBinding "QProperty<")

# The first file that uses one of those words, or empty.
function(mg_shared_cache_unsafe_file out)
    set(${out} "" PARENT_SCOPE)
    list(JOIN MG_SHARED_CACHE_WORDS "|" any_word)
    foreach(path IN LISTS ARGN)
        file(STRINGS "${path}" hit REGEX "${any_word}" LIMIT_COUNT 1)
        if(hit)
            set(${out} "${path}" PARENT_SCOPE)
            return()
        endif()
    endforeach()
endfunction()

# Every target of a directory and its subdirectories.
function(_mg_shared_cache_targets dir out)
    get_property(found DIRECTORY "${dir}" PROPERTY BUILDSYSTEM_TARGETS)
    get_property(subdirs DIRECTORY "${dir}" PROPERTY SUBDIRECTORIES)
    foreach(sub IN LISTS subdirs)
        _mg_shared_cache_targets("${sub}" more)
        list(APPEND found ${more})
    endforeach()
    set(${out} "${found}" PARENT_SCOPE)
endfunction()

# The source files of a target that exist now, as absolute paths.
function(_mg_shared_cache_sources target out)
    get_target_property(sources ${target} SOURCES)
    get_target_property(source_dir ${target} SOURCE_DIR)
    set(found "")
    foreach(source IN LISTS sources)
        get_filename_component(path "${source}" ABSOLUTE BASE_DIR "${source_dir}")
        get_filename_component(extension "${source}" LAST_EXT)
        if(extension IN_LIST _MG_CODE_EXTENSIONS AND EXISTS "${path}")
            list(APPEND found "${path}")
        endif()
    endforeach()
    set(${out} "${found}" PARENT_SCOPE)
endfunction()
set(_MG_CODE_EXTENSIONS .c .cpp .h .hpp .inc)

# Runs after the whole project is configured, so it sees every target.
function(_mg_share_product_objects main)
    file(GLOB_RECURSE headers "${PROJECT_SOURCE_DIR}/include/*.h" "${PROJECT_SOURCE_DIR}/src/*.h"
         "${PROJECT_SOURCE_DIR}/tools/*.h" "${PROJECT_SOURCE_DIR}/plugins/*.h" "${PROJECT_BINARY_DIR}/src/generated/*.h")
    mg_shared_cache_unsafe_file(unsafe ${headers})
    if(unsafe)
        message(STATUS "MidiGenesis: shared compiler cache off: ${unsafe} uses one of: ${MG_SHARED_CACHE_WORDS}")
        return()
    endif()

    mg_shared_cache_environment("${main}" environment)
    set(shared_launcher "${CMAKE_COMMAND}" -E env --unset=SCCACHE_BASEDIRS --unset=SCCACHE_CONF ${environment}
        "${MG_SCCACHE_PROGRAM}")
    set(launcher "$<IF:$<CONFIG:Release>,${shared_launcher},${MG_SCCACHE_PROGRAM}>")

    set(shared 0)
    foreach(dir IN ITEMS src tools)
        _mg_shared_cache_targets("${PROJECT_SOURCE_DIR}/${dir}" targets)
        foreach(target IN LISTS targets)
            get_target_property(type ${target} TYPE)
            if(type STREQUAL "UTILITY" OR type STREQUAL "INTERFACE_LIBRARY")
                continue()
            endif()
            _mg_shared_cache_sources(${target} sources)
            mg_shared_cache_unsafe_file(unsafe ${sources})
            if(unsafe)
                message(STATUS "MidiGenesis: ${target} is not shared: ${unsafe} uses one of: ${MG_SHARED_CACHE_WORDS}")
            else()
                set_target_properties(${target} PROPERTIES C_COMPILER_LAUNCHER "${launcher}"
                                                           CXX_COMPILER_LAUNCHER "${launcher}")
                math(EXPR shared "${shared} + 1")
            endif()
        endforeach()
    endforeach()
    # cmake/build_token.cmake starts the second server when this folder exists.
    file(MAKE_DIRECTORY "${main}/.sccache-shared")
    message(STATUS "MidiGenesis: shared compiler cache active for ${shared} product targets: ${main}/.sccache-shared")
endfunction()

if(MG_COMPILER_CACHE_STATUS STREQUAL "active")
    # <main>/.claude/worktrees/<folder>
    cmake_path(GET PROJECT_SOURCE_DIR FILENAME _mg_folder)
    cmake_path(GET PROJECT_SOURCE_DIR PARENT_PATH _mg_worktrees)
    cmake_path(GET _mg_worktrees PARENT_PATH _mg_claude)
    cmake_path(GET _mg_claude PARENT_PATH _mg_main)
    set(_mg_may_share FALSE)
    if(_mg_worktrees STREQUAL "${_mg_main}/.claude/worktrees")
        mg_shared_cache_folder_may_share("${_mg_folder}" _mg_may_share)
    endif()
    if(_mg_may_share AND NOT MIDIGENESIS_SCCACHE_SHARED)
        # Only a message: a folder that is already configured keeps its setting.
        message(STATUS "MidiGenesis: shared compiler cache OFF in ${_mg_folder}: product code that another folder already "
                       "compiled is compiled again here. For a new build folder, configure with "
                       "-DMIDIGENESIS_SCCACHE_SHARED=ON. In a folder that is already built, that recompiles its product "
                       "files once.")
    elseif(_mg_may_share)
        cmake_language(EVAL CODE "cmake_language(DEFER DIRECTORY [[${CMAKE_SOURCE_DIR}]] CALL _mg_share_product_objects [[${_mg_main}]])")
    elseif(MIDIGENESIS_SCCACHE_SHARED)
        message(STATUS "MidiGenesis: shared compiler cache off: ${PROJECT_SOURCE_DIR} is not a listed build folder")
    endif()
endif()
