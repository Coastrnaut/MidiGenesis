# Kill a program at a stored write, not after a fixed time (the macOS run of 2026-12-24 finished its whole run before
# the shortest time limit, so a time limit killed nothing there; on Windows the gate-4b time points missed the stored
# write too). A cmake -P script can't learn the id of a program it starts, so a small launcher starts it and writes
# the id: /bin/sh off Windows, Windows PowerShell (a script written at run time, as tests/evidence/record_scan does) on
# Windows. The watcher asks the launcher to end the program (kill -9 from the shell, Process.Kill in PowerShell).
#
# Use from a test script:
#   include(kill_at_write.cmake)
#   kill_at_write(<result var> WATCH <file or folder>... AT <n> WORK <scratch folder> [CWD <folder>] COMMAND <program> <args>...)
# The program starts only once the watcher has taken its first look. The watcher then compares, in a tight loop, the
# names, sizes, modification times (microseconds) and, up to 4 MiB, contents of the watched files and of everything below the watched folders;
# at the <n>-th change it has the launcher kill the program; AT 0 kills it as soon as it has started. <result var> is "killed at change <n>" or "ended by itself
# (<changes> changes seen)"; <result var>_EXIT is the program's exit code when it ended by itself (empty when killed)
# and <result var>_OUT its standard output. A wrong call or a watcher that never sees the program start stops the test
# (FATAL_ERROR).
#
# Watcher mode (internal): cmake -DMG_KAW_WATCH=<list> -DMG_KAW_AT=<n> -DMG_KAW_DIR=<folder> -P kill_at_write.cmake
cmake_minimum_required(VERSION 3.25)

# Asks the launcher, which holds the program, to end it at once (a kill program started from here takes longer to start
# than the stored writes of a run last); <rc> is 0 when the program was still running and is now killed.
function(_kaw_kill rc)
    file(WRITE "${MG_KAW_DIR}/kill" "")
    set(krc 1)
    foreach(i RANGE 1 6000)
        if(EXISTS "${MG_KAW_DIR}/done")
            break()
        endif()
        execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 0.005)
    endforeach()
    if(EXISTS "${MG_KAW_DIR}/killed")
        file(STRINGS "${MG_KAW_DIR}/killed" k LIMIT_COUNT 1)
        if(k STREQUAL "yes")
            set(krc 0)
        endif()
    endif()
    set(${rc} "${krc}" PARENT_SCOPE)
endfunction()

# What a person would see changing: every entry below the watched paths with its size and time.
function(_kaw_look out)
    set(sig "")
    foreach(p IN LISTS MG_KAW_WATCH)
        if(IS_DIRECTORY "${p}")
            file(GLOB_RECURSE entries LIST_DIRECTORIES true "${p}/*")
            list(SORT entries)
        else()
            set(entries "${p}")
        endif()
        foreach(e IN LISTS entries)
            # A file may go away between two steps (SQLite removes its -wal and -shm files when the last connection
            # closes), and file(SIZE) on a missing file stops the script, so each file is first copied (a failed copy
            # is not fatal) and the copy is measured. Small files count by content too: Windows updates the time of a
            # file that is still open only later, and SQLite's shared-memory index changes with every stored transaction.
            file(TIMESTAMP "${e}" when "%s%f" UTC)
            if(IS_DIRECTORY "${e}")
                string(APPEND sig "${e}|dir|${when}\n")
                continue()
            endif()
            file(REMOVE "${MG_KAW_DIR}/look.copy")
            file(COPY_FILE "${e}" "${MG_KAW_DIR}/look.copy" RESULT copied)
            if(NOT copied EQUAL 0 OR NOT EXISTS "${MG_KAW_DIR}/look.copy")
                string(APPEND sig "${e}|absent\n")
                continue()
            endif()
            file(SIZE "${MG_KAW_DIR}/look.copy" size)
            set(hash "-")
            if(size LESS_EQUAL 4194304)
                file(SHA1 "${MG_KAW_DIR}/look.copy" hash)
            endif()
            string(APPEND sig "${e}|${size}|${when}|${hash}\n")
        endforeach()
    endforeach()
    set(${out} "${sig}" PARENT_SCOPE)
endfunction()

if(DEFINED MG_KAW_DIR)
    string(REPLACE "|" ";" MG_KAW_WATCH "${MG_KAW_WATCH}")
    _kaw_look(last)
    file(WRITE "${MG_KAW_DIR}/ready" "")
    # The launcher writes the program's id once it has started it, and "done" once it has ended.
    set(waited 0)
    while(NOT EXISTS "${MG_KAW_DIR}/pid")
        execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 0.005)
        math(EXPR waited "${waited} + 1")
        if(waited GREATER 6000)
            file(WRITE "${MG_KAW_DIR}/result" "watcher: the program never started")
            return()
        endif()
    endwhile()
    # Only that the file is there counts; it isn't read: right after the launcher's rename Windows can still refuse to open it
    # (gate 31, MG-4875), and the launcher itself ends the program.
    set(changes 0)
    if(MG_KAW_AT EQUAL 0)
        _kaw_kill(krc)
        if(krc EQUAL 0)
            file(WRITE "${MG_KAW_DIR}/result" "killed at start")
        else()
            file(WRITE "${MG_KAW_DIR}/result" "ended by itself (too fast to kill at start)")
        endif()
        return()
    endif()
    while(NOT EXISTS "${MG_KAW_DIR}/done")
        _kaw_look(now)
        if(NOT now STREQUAL last)
            set(last "${now}")
            math(EXPR changes "${changes} + 1")
            if(changes GREATER_EQUAL MG_KAW_AT)
                _kaw_kill(krc)
                if(krc EQUAL 0)
                    file(WRITE "${MG_KAW_DIR}/result" "killed at change ${changes}")
                else()
                    file(WRITE "${MG_KAW_DIR}/result" "ended by itself (${changes} changes seen; too late to kill)")
                endif()
                return()
            endif()
        endif()
    endwhile()
    file(WRITE "${MG_KAW_DIR}/result" "ended by itself (${changes} changes seen)")
    return()
endif()

set(_MG_KAW_SELF "${CMAKE_CURRENT_LIST_FILE}")
function(kill_at_write out)
    cmake_parse_arguments(PARSE_ARGV 1 K "" "AT;WORK;CWD" "WATCH;COMMAND")
    if(NOT K_WATCH OR K_AT STREQUAL "" OR NOT K_WORK OR NOT K_COMMAND)
        message(FATAL_ERROR "kill_at_write: needs WATCH, AT, WORK and COMMAND")
    endif()
    file(REMOVE_RECURSE "${K_WORK}")
    file(MAKE_DIRECTORY "${K_WORK}")
    if(NOT K_CWD)
        set(K_CWD "${K_WORK}")
    endif()
    list(JOIN K_WATCH "|" watch)
    # The launcher waits for the watcher's first look, starts the program, writes its id, waits for it and then writes
    # its exit code and "done" (also when it was killed).
    if(CMAKE_HOST_WIN32)
        # The program and its command line go through files, so no quoting rule of PowerShell touches them. Each argument
        # is quoted as the C runtime reads a command line (the arguments here hold no backslash before a quote).
        list(GET K_COMMAND 0 exe)
        list(SUBLIST K_COMMAND 1 -1 args)
        set(line "")
        foreach(a IN LISTS args)
            string(REPLACE "\"" "\\\"" a "${a}")
            string(APPEND line " \"${a}\"")
        endforeach()
        file(TO_NATIVE_PATH "${exe}" exe)
        file(TO_NATIVE_PATH "${K_CWD}" cwd)
        file(WRITE "${K_WORK}/exe.txt" "${exe}")
        file(WRITE "${K_WORK}/cwd.txt" "${cwd}")
        file(WRITE "${K_WORK}/args.txt" "${line}")
        file(WRITE "${K_WORK}/launch.ps1" [==[
param($d)
$ErrorActionPreference = 'Stop'
$n = 0
while (-not (Test-Path "$d/ready")) { Start-Sleep -Milliseconds 5; $n++; if ($n -gt 6000) { exit 3 } }
$exe = [IO.File]::ReadAllText("$d/exe.txt"); $cwd = [IO.File]::ReadAllText("$d/cwd.txt"); $line = [IO.File]::ReadAllText("$d/args.txt")
$p = Start-Process -FilePath $exe -ArgumentList $line -WorkingDirectory $cwd -NoNewWindow -PassThru `
     -RedirectStandardOutput "$d/out" -RedirectStandardError "$d/err"
$null = $p.Handle  # keeps the exit code readable after the end
Set-Content -Path "$d/pid.tmp" -Value $p.Id -Encoding ascii
Move-Item "$d/pid.tmp" "$d/pid"
while (-not $p.HasExited) {
    if ([IO.File]::Exists("$d/kill")) {
        $k = 'yes'
        try { $p.Kill() } catch { $k = 'no' }
        Set-Content -Path "$d/killed" -Value $k -Encoding ascii
        break
    }
    Start-Sleep -Milliseconds 1
}
$p.WaitForExit()
Set-Content -Path "$d/exit" -Value $p.ExitCode -Encoding ascii
Set-Content -Path "$d/done" -Value '' -Encoding ascii
]==])
        find_program(MG_KAW_POWERSHELL NAMES powershell HINTS "$ENV{SystemRoot}/System32/WindowsPowerShell/v1.0" REQUIRED)
        set(launcher "${MG_KAW_POWERSHELL}" -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "${K_WORK}/launch.ps1" "${K_WORK}")
    else()
        # One command per line: a semicolon would split the script into several arguments (a CMake list).
        set(script [=[d="$1"
cd "$2" || exit 4
shift 2
n=0
while [ ! -e "$d/ready" ]
do
  sleep 0.005
  n=$((n+1))
  if [ $n -gt 6000 ]
  then
    exit 3
  fi
done
"$@" >"$d/out" 2>"$d/err" &
p=$!
echo $p > "$d/pid.tmp"
mv "$d/pid.tmp" "$d/pid"
while kill -0 $p 2>/dev/null
do
  if [ -e "$d/kill" ]
  then
    if kill -9 $p 2>/dev/null
    then
      echo yes > "$d/killed"
    else
      echo no > "$d/killed"
    fi
    break
  fi
done
wait $p
echo $? > "$d/exit"
: > "$d/done"]=])
        set(launcher /bin/sh -c "${script}" sh "${K_WORK}" "${K_CWD}" ${K_COMMAND})
    endif()
    execute_process(COMMAND ${launcher}
                    COMMAND "${CMAKE_COMMAND}" "-DMG_KAW_WATCH=${watch}" -DMG_KAW_AT=${K_AT} "-DMG_KAW_DIR=${K_WORK}" -P "${_MG_KAW_SELF}"
                    TIMEOUT 600 RESULTS_VARIABLE rcs)
    if(NOT EXISTS "${K_WORK}/result")
        message(FATAL_ERROR "kill_at_write: the watcher left no result (${rcs})")
    endif()
    file(READ "${K_WORK}/result" result)
    if(result MATCHES "^watcher:")
        message(FATAL_ERROR "kill_at_write: ${result}")
    endif()
    set(code "")
    if(NOT result MATCHES "^killed" AND EXISTS "${K_WORK}/exit")
        file(STRINGS "${K_WORK}/exit" code LIMIT_COUNT 1)
    endif()
    set(text "")
    if(EXISTS "${K_WORK}/out")
        file(READ "${K_WORK}/out" text)
    endif()
    set(${out} "${result}" PARENT_SCOPE)
    set(${out}_EXIT "${code}" PARENT_SCOPE)
    set(${out}_OUT "${text}" PARENT_SCOPE)
endfunction()
