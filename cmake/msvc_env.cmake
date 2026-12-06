# Run a command inside the MSVC x64 developer environment (vcvars64), for the Ninja presets.
#
#   cmake -P cmake/msvc_env.cmake -- <command> [args...]
#
# Examples (agents put the build token wrapper inside this one):
#   cmake -P cmake/msvc_env.cmake -- cmake --preset windows-msvc-ninja
#   cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release
#   cmake -P cmake/msvc_env.cmake -- ctest --preset windows-msvc-ninja-release
#
# The Ninja generator, unlike the Visual Studio generator, needs cl.exe, link.exe, the Windows SDK and ninja.exe on the
# environment. This wrapper finds the newest Visual Studio with the x64 C++ tools (vswhere), loads vcvars64.bat once
# with -vcvars_ver=<MSVC tools version>, copies the resulting environment into this process and runs the command with
# it. The tools version is pinned to the compiler CI uses (MSVC 14.44, cl 19.44; the 14.5x compiler never emits C4127):
# knob MG_MSVC_TOOLS_VERSION below (environment variable; default in cmake/MidiGenesisToolsetCache.cmake). vcvars also puts Visual Studio's own
# ninja.exe first on PATH, ahead of any other ninja.exe (one host has AMD Vivado's earlier on PATH).
# When the environment is already a developer environment for x64 (VSCMD_ARG_TGT_ARCH=x64) whose VCToolsVersion starts
# with the pinned version, it is used as it is; otherwise vcvars64 is loaded.
#
# Compiler cache: when SCCACHE_DIR is not set, it is set to <main checkout>/.sccache (gitignored), found from the git
# common directory, so every slot, worktree and gate shares one cache. sccache itself is only used when it is installed
# by hand and the configure preset opts in (MIDIGENESIS_SCCACHE, cmake/MidiGenesisCompilerCache.cmake); nothing here
# downloads or installs it.
#
# Exit code: the command's exit code; 1 when the developer environment cannot be found or loaded, including when the
# pinned MSVC tools version is not installed (never a silent fallback to another compiler).
# Portability: Windows-only by nature (MSVC). Allowlisted in tools/repo_check/checks/tooling_portable.cpp.

cmake_minimum_required(VERSION 3.29)

# --- pinned MSVC tools version (the one knob: MG_MSVC_TOOLS_VERSION, default 14.44) ------------------------------------
include("${CMAKE_CURRENT_LIST_DIR}/MidiGenesisToolsetCache.cmake")
mg_msvc_tools_version(MG_MSVC_TOOLS_VERSION)

set(_args "")
set(_seen FALSE)
math(EXPR _last "${CMAKE_ARGC} - 1")
foreach(i RANGE 0 ${_last})
    if(_seen)
        list(APPEND _args "${CMAKE_ARGV${i}}")
    elseif("${CMAKE_ARGV${i}}" STREQUAL "--")
        set(_seen TRUE)
    endif()
endforeach()
if(NOT _args)
    message(FATAL_ERROR "msvc_env: no command given (usage: cmake -P cmake/msvc_env.cmake -- <command> [args...])")
endif()

# --- shared compiler cache directory ---------------------------------------------------------------------------------
if("$ENV{SCCACHE_DIR}" STREQUAL "")
    get_filename_component(_here "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
    execute_process(COMMAND git -C "${_here}" rev-parse --path-format=absolute --git-common-dir
                    OUTPUT_VARIABLE _common OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE _rc ERROR_QUIET)
    if(_rc EQUAL 0 AND NOT _common STREQUAL "")
        get_filename_component(_main "${_common}/.." ABSOLUTE)
        set(ENV{SCCACHE_DIR} "${_main}/.sccache")
    endif()
endif()

# --- developer environment ---------------------------------------------------------------------------------------------
string(FIND "$ENV{VCToolsVersion}" "${MG_MSVC_TOOLS_VERSION}" _ver_at)
if(NOT "$ENV{VSCMD_ARG_TGT_ARCH}" STREQUAL "x64" OR NOT _ver_at EQUAL 0)
    set(_pf86_name "ProgramFiles(x86)")
    set(_pf86 "$ENV{${_pf86_name}}")
    if(_pf86 STREQUAL "")
        set(_pf86 "C:/Program Files (x86)")
    endif()
    set(_vswhere "${_pf86}/Microsoft Visual Studio/Installer/vswhere.exe")
    if(NOT EXISTS "${_vswhere}")
        message(STATUS "msvc_env: vswhere.exe not found at ${_vswhere}")
        cmake_language(EXIT 1)
    endif()
    execute_process(COMMAND "${_vswhere}" -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64
                            -property installationPath
                    OUTPUT_VARIABLE _vs OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE _rc)
    string(REGEX REPLACE "[\r\n].*" "" _vs "${_vs}")
    set(_vcvars "${_vs}/VC/Auxiliary/Build/vcvars64.bat")
    if(NOT _rc EQUAL 0 OR _vs STREQUAL "" OR NOT EXISTS "${_vcvars}")
        message(STATUS "msvc_env: no Visual Studio with the x64 C++ tools found (vswhere: '${_vs}')")
        cmake_language(EXIT 1)
    endif()

    # Load vcvars64 once in a child shell and print the resulting environment.
    string(RANDOM LENGTH 8 _id)
    set(_probe "$ENV{TEMP}/mg_msvc_env_${_id}.bat")
    file(TO_NATIVE_PATH "${_vcvars}" _vcvars_native)
    message(STATUS "msvc_env: loading vcvars64 with MSVC tools ${MG_MSVC_TOOLS_VERSION} (-vcvars_ver=${MG_MSVC_TOOLS_VERSION})")
    file(WRITE "${_probe}" "@call \"${_vcvars_native}\" -vcvars_ver=${MG_MSVC_TOOLS_VERSION} >nul\r\n@if errorlevel 1 exit /b 1\r\n@set\r\n")
    execute_process(COMMAND cmd /c "${_probe}" OUTPUT_VARIABLE _env RESULT_VARIABLE _rc ERROR_VARIABLE _err)
    file(REMOVE "${_probe}")
    if(NOT _rc EQUAL 0 OR NOT _env MATCHES "VSCMD_ARG_TGT_ARCH=x64"
       OR NOT _env MATCHES "VCToolsVersion=${MG_MSVC_TOOLS_VERSION}")
        message(STATUS "msvc_env: loading ${_vcvars} with -vcvars_ver=${MG_MSVC_TOOLS_VERSION} failed (exit ${_rc}) ${_err}")
        message(STATUS "msvc_env: install MSVC v143 ${MG_MSVC_TOOLS_VERSION} build tools (Visual Studio Installer, "
                       "Individual components: MSVC v143 x64/x86 build tools ${MG_MSVC_TOOLS_VERSION}), or set the "
                       "environment variable MG_MSVC_TOOLS_VERSION to an installed MSVC tools version")
        cmake_language(EXIT 1)
    endif()

    # Copy NAME=VALUE lines into this process. Values may contain ';' and may end with '\' (VSINSTALLDIR), which would
    # escape the list separator, so protect both from list splitting.
    string(REPLACE "\\" "<MG_BS>" _env "${_env}")
    string(REPLACE ";" "<MG_SEMI>" _env "${_env}")
    string(REPLACE "\r" "" _env "${_env}")
    string(REPLACE "\n" ";" _lines "${_env}")
    foreach(_line IN LISTS _lines)
        if(_line MATCHES "^([^=]+)=(.*)$")
            set(_name "${CMAKE_MATCH_1}")
            string(REPLACE "<MG_SEMI>" ";" _value "${CMAKE_MATCH_2}")
            string(REPLACE "<MG_BS>" "\\" _value "${_value}")
            set(ENV{${_name}} "${_value}")
        endif()
    endforeach()
endif()

# Visual Studio's own ninja.exe goes first on PATH: vcvars does not always put it ahead of another ninja.exe already on
# PATH (one host has AMD Vivado's), and the Ninja generator takes the first one it finds.
set(_vsninja "$ENV{VSINSTALLDIR}/Common7/IDE/CommonExtensions/Microsoft/CMake/Ninja")
if(NOT "$ENV{VSINSTALLDIR}" STREQUAL "" AND EXISTS "${_vsninja}/ninja.exe")
    file(TO_NATIVE_PATH "${_vsninja}" _vsninja_native)
    set(ENV{PATH} "${_vsninja_native};$ENV{PATH}")
endif()

execute_process(COMMAND ${_args} RESULT_VARIABLE _rc)
if(NOT _rc MATCHES "^[0-9]+$")
    message(STATUS "msvc_env: command did not run: ${_rc}")
    cmake_language(EXIT 1)
endif()
cmake_language(EXIT ${_rc})
