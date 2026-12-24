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
# environment. This wrapper finds the newest Visual Studio with the x64 C++ tools (vswhere), loads vcvars64.bat once,
# copies the resulting environment into this process and runs the command with it. vcvars also puts Visual Studio's own
# ninja.exe first on PATH, ahead of any other ninja.exe (one host has AMD Vivado's earlier on PATH).
# When the environment is already a developer environment for x64 (VSCMD_ARG_TGT_ARCH=x64), it is used as it is.
#
# Compiler cache: when SCCACHE_DIR is not set, it is set to <main checkout>/.sccache (gitignored), found from the git
# common directory, so every slot, worktree and gate uses one cache folder (entries are per checkout path; see the
# SCCACHE_BASEDIRS note below) and SCCACHE_CACHE_SIZE defaults to 60G. sccache itself is only used when it is installed
# by hand and the configure preset opts in (MIDIGENESIS_SCCACHE, cmake/MidiGenesisCompilerCache.cmake); nothing here
# downloads or installs it.
#
# Exit code: the command's exit code; 1 when the developer environment cannot be found or loaded.
# Portability: the developer environment is Windows-only by nature (MSVC; allowlisted in
# tools/repo_check/checks/tooling_portable.cpp). On any other host (cmake/host_platform.cmake; MG-988) this wrapper is
# a pass-through: it runs the command unchanged with the same exit code and never looks for Visual Studio.

cmake_minimum_required(VERSION 3.29)

# _args is only for looking at the command. As a list it splits an argument that contains a semicolon and drops an empty
# one, so the command itself runs from _quoted: one quoted "${CMAKE_ARGVn}" per argument, which arrives unchanged.
set(_args "")
set(_quoted "")
set(_seen FALSE)
math(EXPR _last "${CMAKE_ARGC} - 1")
foreach(i RANGE 0 ${_last})
    if(_seen)
        list(APPEND _args "${CMAKE_ARGV${i}}")
        string(APPEND _quoted " \"\${CMAKE_ARGV${i}}\"")
    elseif("${CMAKE_ARGV${i}}" STREQUAL "--")
        set(_seen TRUE)
    endif()
endforeach()
if(NOT _args)
    message(FATAL_ERROR "msvc_env: no command given (usage: cmake -P cmake/msvc_env.cmake -- <command> [args...])")
endif()

include("${CMAKE_CURRENT_LIST_DIR}/host_platform.cmake" OPTIONAL RESULT_VARIABLE _mg_host_rule)
if(NOT _mg_host_rule)
    # Copied without its sibling host_platform.cmake (test fixtures copy single scripts): the real host's values.
    if(CMAKE_HOST_WIN32)
        set(MG_HOST_WINDOWS ON)
        set(MG_HOST_EXE ".exe")
        set(MG_HOST_PRESET_FAMILY "windows-msvc")
    else()
        set(MG_HOST_WINDOWS OFF)
        set(MG_HOST_EXE "")
        set(MG_HOST_PRESET_FAMILY "linux-gcc")
    endif()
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
# Cache size: sccache's default 10 GiB filled within two days and evicted most entries (0.35% hits on 19,696 compiles,
# 2026-12-07). The server reads this once when it starts, so a new value takes effect after `sccache --stop-server`.
# 60G: the build engineer's cache sizes after gate 2 (decision 437: main cache 60 GB, shared cache 20 GB); 100G before.
if("$ENV{SCCACHE_CACHE_SIZE}" STREQUAL "")
    set(ENV{SCCACHE_CACHE_SIZE} "60G")
endif()
# No SCCACHE_BASEDIRS on purpose: sccache then ignores the folder inside string literals too, and hands one slot an
# object that reads another slot's files (measured 2026-12-07 and 2026-12-12). Product code is shared between build
# folders in a safe way instead, through a second server: cmake/MidiGenesisSharedCache.cmake.

# --- temporary folder beside the checkout (build engineer 2026-12-07; moved 2026-12-09) -------------------------------
# Compilers (cl, link, MSBuild) and tests write their temporary files to TEMP/TMP. The owner excluded C:\GIT from
# Defender scanning on 2026-12-07; %LOCALAPPDATA%\Temp is not excluded, so every temporary file there was still scanned
# on create and on open. TEMP, TMP and TMPDIR therefore point to <main checkout>-tmp, the sibling folder of the main
# checkout (C:/GIT/MidiGenesis -> C:/GIT/MidiGenesis-tmp, shared by every slot, as the system temp folder was).
# MG-769 amendment 001 (lead decision 2026-12-09, reversible, research certificate B): it lies OUTSIDE every git
# checkout, so a planted root made in it without its own .git never resolves to the checkout (the earlier
# <main>/.claude/worktrees/tmp did). MG_SYSTEM_TEMP=1 keeps the system temp folder.
if(NOT "$ENV{MG_SYSTEM_TEMP}" STREQUAL "1")
    get_filename_component(_tmp_here "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
    execute_process(COMMAND git -C "${_tmp_here}" rev-parse --path-format=absolute --git-common-dir
                    OUTPUT_VARIABLE _tmp_common OUTPUT_STRIP_TRAILING_WHITESPACE RESULT_VARIABLE _tmp_rc ERROR_QUIET)
    if(_tmp_rc EQUAL 0 AND NOT _tmp_common STREQUAL "")
        get_filename_component(_tmp_main "${_tmp_common}/.." ABSOLUTE)
        file(TO_NATIVE_PATH "${_tmp_main}-tmp" _tmp_dir)
        file(MAKE_DIRECTORY "${_tmp_main}-tmp")
        set(ENV{TEMP} "${_tmp_dir}")
        set(ENV{TMP} "${_tmp_dir}")
        set(ENV{TMPDIR} "${_tmp_dir}")
    endif()
endif()

# --- developer environment (Windows hosts only) ------------------------------------------------------------------------
if(MG_HOST_WINDOWS AND NOT "$ENV{VSCMD_ARG_TGT_ARCH}" STREQUAL "x64")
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
    file(WRITE "${_probe}" "@call \"${_vcvars_native}\" >nul\r\n@if errorlevel 1 exit /b 1\r\n@set\r\n")
    execute_process(COMMAND cmd /c "${_probe}" OUTPUT_VARIABLE _env RESULT_VARIABLE _rc ERROR_VARIABLE _err)
    file(REMOVE "${_probe}")
    if(NOT _rc EQUAL 0 OR NOT _env MATCHES "VSCMD_ARG_TGT_ARCH=x64")
        message(STATUS "msvc_env: loading ${_vcvars} failed (exit ${_rc}) ${_err}")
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
if(MG_HOST_WINDOWS AND NOT "$ENV{VSINSTALLDIR}" STREQUAL "" AND EXISTS "${_vsninja}/ninja.exe")
    file(TO_NATIVE_PATH "${_vsninja}" _vsninja_native)
    set(ENV{PATH} "${_vsninja_native};$ENV{PATH}")
endif()

cmake_language(EVAL CODE "execute_process(COMMAND ${_quoted} RESULT_VARIABLE _rc)")
if(NOT _rc MATCHES "^[0-9]+$")
    message(STATUS "msvc_env: command did not run: ${_rc}")
    cmake_language(EXIT 1)
endif()
cmake_language(EXIT ${_rc})
