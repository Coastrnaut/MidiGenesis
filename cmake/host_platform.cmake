# Host platform rule of the agent, slot and gate scripts (MG-986..988, Round 7 L2): the one place where the cmake -P
# scripts (msvc_env.cmake, agent_slot.cmake, gate.cmake, build_token.cmake) ask which host they run
# on, instead of scattered CMAKE_HOST_WIN32 tests. Windows values are the literals the scripts used before, so Windows
# behaviour is unchanged. Linux x64 is the second platform (owner amendment 2026-12-06): dev fixtures only, the run of
# record stays on Windows.
#
# Sets:
#   MG_HOST_WINDOWS        ON on a Windows host, OFF elsewhere
#   MG_HOST_EXE            executable suffix: ".exe" on Windows, "" elsewhere
#   MG_HOST_PRESET_FAMILY  configure preset family: windows-msvc on Windows, macos-appleclang on a real macOS host
#                          (docs/lab/macos.md MAC-CFG-005; evaluation only, never a run of record), linux-gcc elsewhere
#                          (MG-983 preset names)
# Test-only input: MG_SIMULATE_HOST=windows|posix (governance.r7_cmake_scripts_portable) replaces the real host;
# unset means the real host; any other value stops the script. Standard CMake only: no command is run here. The
# scripts include this file OPTIONAL with the real-host values as fallback, because test fixtures copy single scripts.
include_guard(GLOBAL)

if(DEFINED MG_SIMULATE_HOST AND NOT "${MG_SIMULATE_HOST}" STREQUAL "")
    if(MG_SIMULATE_HOST STREQUAL "windows")
        set(MG_HOST_WINDOWS ON)
    elseif(MG_SIMULATE_HOST STREQUAL "posix")
        set(MG_HOST_WINDOWS OFF)
    else()
        message(FATAL_ERROR "host_platform: MG_SIMULATE_HOST must be windows or posix (got '${MG_SIMULATE_HOST}')")
    endif()
elseif(CMAKE_HOST_WIN32)
    set(MG_HOST_WINDOWS ON)
else()
    set(MG_HOST_WINDOWS OFF)
endif()

if(MG_HOST_WINDOWS)
    set(MG_HOST_EXE ".exe")
    set(MG_HOST_PRESET_FAMILY "windows-msvc")
else()
    set(MG_HOST_EXE "")
    set(MG_HOST_PRESET_FAMILY "linux-gcc")
    # A simulated posix host stays linux-gcc, so governance.r7_cmake_scripts_portable sees the same values everywhere.
    if(CMAKE_HOST_APPLE AND (NOT DEFINED MG_SIMULATE_HOST OR "${MG_SIMULATE_HOST}" STREQUAL ""))
        set(MG_HOST_PRESET_FAMILY "macos-appleclang")
    endif()
endif()
