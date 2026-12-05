# CTest governance.r6_owner_tools_cmake (MG-865, R6-289): every dry run and negative path of the owner CMake scripts
# in cmake/owner/, with no DAW, device or GPU. A stand-in program (mg_owner_standin) plays REAPER and the test runners:
# it records each start in a marker file, so a dry run that starts a program is detected. Live runs against a scratch
# APPDATA folder and a fixture default set; GPU and MIDI checks against an empty build folder and a scratch evidence
# root. Prints "owner tools cmake: OK (<n> cases)" or one FAIL line per case.
#   cmake -DMG_ROOT=<repo> -DMG_STANDIN=<mg_owner_standin> -DMG_WORK=<scratch dir> -P r6-289-owner-tools.cmake
# Portable: execute_process with `cmake -E env` only; no cmd or powershell.
cmake_minimum_required(VERSION 3.25)
foreach(v MG_ROOT MG_STANDIN MG_WORK)
    if(NOT DEFINED ${v} OR "${${v}}" STREQUAL "")
        message(FATAL_ERROR "r6-289 owner tools: ${v} is required")
    endif()
endforeach()
set(OWNER "${MG_ROOT}/cmake/owner")
file(REMOVE_RECURSE "${MG_WORK}")
file(MAKE_DIRECTORY "${MG_WORK}")
set(W "${MG_WORK}")
set(TOTAL 0)
set(FAILED 0)

function(expect name ok why)
    math(EXPR t "${TOTAL} + 1")
    set(TOTAL ${t} PARENT_SCOPE)
    if(NOT ok)
        math(EXPR f "${FAILED} + 1")
        set(FAILED ${f} PARENT_SCOPE)
        message(NOTICE "FAIL ${name}: ${why}")
    endif()
endfunction()

# run_owner(<script> ENV <k=v>... DEFS <-Dx=y>...): sets RC and OUT in the caller.
function(run_owner script)
    cmake_parse_arguments(R "" "" "ENV;DEFS" ${ARGN})
    execute_process(
        COMMAND "${CMAKE_COMMAND}" -E env SESSIONNAME=Console "MG_STANDIN_MARKER=${W}/unused.marker" ${R_ENV}
                "${CMAKE_COMMAND}" ${R_DEFS} -P "${OWNER}/${script}"
        OUTPUT_VARIABLE o ERROR_VARIABLE e RESULT_VARIABLE rc TIMEOUT 120)
    set(RC "${rc}" PARENT_SCOPE)
    set(OUT "${o}${e}" PARENT_SCOPE)
endfunction()

# check(<name> <want_rc> <regex> [ABSENT <path>...] [PRESENT <path>...]): checks RC/OUT and paths.
macro(check name want_rc rx)
    cmake_parse_arguments(C "" "" "ABSENT;PRESENT" ${ARGN})
    set(_ok TRUE)
    set(_why "")
    if(NOT "${RC}" STREQUAL "${want_rc}")
        set(_ok FALSE)
        string(APPEND _why "exit ${RC}, expected ${want_rc}; ")
    endif()
    if(NOT "${rx}" STREQUAL "" AND NOT OUT MATCHES "${rx}")
        set(_ok FALSE)
        string(APPEND _why "output lacks /${rx}/; ")
    endif()
    foreach(_p IN LISTS C_ABSENT)
        if(EXISTS "${_p}")
            set(_ok FALSE)
            string(APPEND _why "exists: ${_p}; ")
        endif()
    endforeach()
    foreach(_p IN LISTS C_PRESENT)
        if(NOT EXISTS "${_p}")
            set(_ok FALSE)
            string(APPEND _why "missing: ${_p}; ")
        endif()
    endforeach()
    if(NOT _ok)
        string(APPEND _why "output:\n${OUT}")
    endif()
    expect("${name}" ${_ok} "${_why}")
endmacro()

# ---- REAPER runner (User Story 1 scenarios 1-3, User Story 3) ----------------------------------------------------
file(WRITE "${W}/jobs.tsv" "in.mid\tout.json\n")
set(R "${W}/reaper")
run_owner(reaper_import.cmake ENV "MG_STANDIN_MARKER=${R}-dry.marker"
    DEFS -DDRY_RUN=ON "-DREAPER=${MG_STANDIN}" "-DJOBS=${W}/jobs.tsv" "-DOUT_DIR=${R}-dry")
check(reaper.dry_run 0 "reaper_import: DRY RUN OK" ABSENT "${R}-dry.marker" "${R}-dry")
run_owner(reaper_import.cmake ENV "MG_STANDIN_MARKER=${R}-done.marker" MG_STANDIN_MODE=reaper-done
    DEFS "-DREAPER=${MG_STANDIN}" "-DJOBS=${W}/jobs.tsv" "-DOUT_DIR=${R}-done")
check(reaper.done 0 "outcome done" PRESENT "${R}-done.marker" "${R}-done/reaper-run.log" "${R}-done/reaper-done.txt")
if(EXISTS "${R}-done.marker")
    file(READ "${R}-done.marker" m)
    if(m MATCHES "-nosplash -new [^\n]*reaper_import_check\\.lua")
        expect(reaper.command_line TRUE "")
    else()
        expect(reaper.command_line FALSE "stand-in saw: ${m}")
    endif()
endif()
run_owner(reaper_import.cmake ENV "MG_STANDIN_MARKER=${R}-exit.marker" MG_STANDIN_MODE=exit
    DEFS "-DREAPER=${MG_STANDIN}" "-DJOBS=${W}/jobs.tsv" "-DOUT_DIR=${R}-exit")
check(reaper.exited_without_done 1 "outcome exited 0" PRESENT "${R}-exit.marker")
run_owner(reaper_import.cmake ENV "MG_STANDIN_MARKER=${R}-slow.marker" MG_STANDIN_MODE=sleep
    DEFS "-DREAPER=${MG_STANDIN}" "-DJOBS=${W}/jobs.tsv" "-DOUT_DIR=${R}-slow" -DTIMEOUT=2)
check(reaper.timeout 1 "outcome timeout" PRESENT "${R}-slow.marker")
run_owner(reaper_import.cmake DEFS "-DREAPER=${W}/no-such-reaper.exe" "-DJOBS=${W}/jobs.tsv" "-DOUT_DIR=${R}-absent")
check(reaper.absent_skipped 4 "reaper_import: SKIPPED" ABSENT "${R}-absent")
run_owner(reaper_import.cmake DEFS "-DJOBS=${W}/jobs.tsv" "-DOUT_DIR=${R}-unset")
check(reaper.not_given_skipped 4 "reaper_import: SKIPPED" ABSENT "${R}-unset")
run_owner(reaper_import.cmake ENV "MG_STANDIN_MARKER=${R}-cap.marker"
    DEFS "-DREAPER=${MG_STANDIN}" "-DJOBS=${W}/jobs.tsv" "-DOUT_DIR=${R}-cap" -DTIMEOUT=301)
check(reaper.timeout_cap 1 "capped at 300" ABSENT "${R}-cap.marker" "${R}-cap")
run_owner(reaper_import.cmake ENV "MG_STANDIN_MARKER=${R}-nojobs.marker"
    DEFS "-DREAPER=${MG_STANDIN}" "-DOUT_DIR=${R}-nojobs")
check(reaper.jobs_required 1 "JOBS" ABSENT "${R}-nojobs.marker")

# ---- Ableton Live runner (User Story 1 scenarios 3-6, User Story 3) ----------------------------------------------
set(APPDATA_DIR "${W}/appdata")
set(REMOTE "${APPDATA_DIR}/Ableton/Live 12.4.16/Preferences/User Remote Scripts")
set(TARGET "${REMOTE}/MidiGenesisCheck")
file(WRITE "${W}/DefaultLiveSet.als" "fixture default set\n")
file(WRITE "${W}/inputs/a.mid" "MThd fixture\n")
file(SHA256 "${W}/inputs/a.mid" sha)
file(WRITE "${W}/inputs/manifest.json" "{\"files\": {\"a.mid\": \"${sha}\", \"notes.txt\": \"x\"}}\n")
file(WRITE "${W}/bad/a.mid" "MThd fixture\n")
string(REPEAT "0" 64 wrong_sha)  # a wrong digest built at run time (no SHA-256 literal in the source)
file(WRITE "${W}/bad/manifest.json" "{\"files\": {\"a.mid\": \"${wrong_sha}\"}}\n")
set(LIVE_ENV "APPDATA=${APPDATA_DIR}")
set(LIVE_DEFS "-DOUT_DIR=${W}/live-out" "-DDEFAULT_SET=${W}/DefaultLiveSet.als")
run_owner(ableton_import.cmake ENV ${LIVE_ENV}
    DEFS -DACTION=stage -DDRY_RUN=ON ${LIVE_DEFS} "-DINPUTS=${W}/inputs" "-DPROJECT_DIR=${W}/proj")
check(live.stage_dry_run 0 "ableton_import: DRY RUN OK" ABSENT "${TARGET}" "${W}/proj" "${W}/live-out")
run_owner(ableton_import.cmake ENV ${LIVE_ENV} DEFS -DACTION=stage ${LIVE_DEFS} "-DINPUTS=${W}/inputs" "-DPROJECT_DIR=${W}/proj")
check(live.stage 0 "staged script and config.json; 1 MIDI files"
    PRESENT "${TARGET}/__init__.py" "${TARGET}/config.json" "${W}/proj/MidiGenesisCheck.als" "${W}/proj/a.mid"
            "${W}/live-out/ableton-stage.json")
if(EXISTS "${TARGET}/config.json")
    file(READ "${TARGET}/config.json" cfg)
    string(JSON root GET "${cfg}" browser_root)
    string(JSON f0 GET "${cfg}" files 0)
    string(JSON nmodes LENGTH "${cfg}" modes)
    if(root STREQUAL "current_project" AND f0 STREQUAL "a.mid" AND nmodes EQUAL 2)
        expect(live.config_json TRUE "")
    else()
        expect(live.config_json FALSE "config.json: ${cfg}")
    endif()
endif()
run_owner(ableton_import.cmake ENV ${LIVE_ENV} DEFS -DACTION=cleanup -DDRY_RUN=ON ${LIVE_DEFS} "-DPROJECT_DIR=${W}/proj")
check(live.cleanup_dry_run 0 "ableton_import: DRY RUN OK" PRESENT "${TARGET}/__init__.py" "${W}/proj/a.mid")
run_owner(ableton_import.cmake ENV ${LIVE_ENV} DEFS -DACTION=stage ${LIVE_DEFS} "-DINPUTS=${W}/inputs" "-DPROJECT_DIR=${W}/proj2")
check(live.already_staged 1 "already staged" ABSENT "${W}/proj2")
run_owner(ableton_import.cmake ENV ${LIVE_ENV} DEFS -DACTION=wait -DTIMEOUT=1 ${LIVE_DEFS})
check(live.wait_timeout 1 "timeout: no done marker")
file(WRITE "${W}/live-out/ableton-done.txt" "done 1\n")
run_owner(ableton_import.cmake ENV ${LIVE_ENV} DEFS -DACTION=wait -DTIMEOUT=5 ${LIVE_DEFS})
check(live.wait_done 0 "done marker after")
run_owner(ableton_import.cmake ENV ${LIVE_ENV} DEFS -DACTION=cleanup ${LIVE_DEFS} "-DPROJECT_DIR=${W}/proj")
check(live.cleanup 0 "staged script folder present: false; project folder present: false"
    ABSENT "${TARGET}" "${W}/proj" "${REMOTE}")
run_owner(ableton_import.cmake ENV ${LIVE_ENV} DEFS -DACTION=stage ${LIVE_DEFS} "-DINPUTS=${W}/bad" "-DPROJECT_DIR=${W}/proj3")
check(live.sha256_mismatch 1 "sha256 mismatch: a.mid" ABSENT "${TARGET}" "${W}/proj3")
file(MAKE_DIRECTORY "${W}/proj4")
run_owner(ableton_import.cmake ENV ${LIVE_ENV} DEFS -DACTION=stage ${LIVE_DEFS} "-DINPUTS=${W}/inputs" "-DPROJECT_DIR=${W}/proj4")
check(live.project_exists 1 "project folder exists" ABSENT "${TARGET}")
run_owner(ableton_import.cmake ENV ${LIVE_ENV}
    DEFS -DACTION=stage "-DOUT_DIR=${W}/live-out" "-DDEFAULT_SET=${W}/no-live/DefaultLiveSet.als"
         "-DINPUTS=${W}/inputs" "-DPROJECT_DIR=${W}/proj5")
check(live.not_installed_skipped 4 "ableton_import: SKIPPED" ABSENT "${TARGET}" "${W}/proj5")
run_owner(ableton_import.cmake ENV ${LIVE_ENV} DEFS -DACTION=wait -DTIMEOUT=1801 ${LIVE_DEFS})
check(live.timeout_cap 1 "capped at 1800")
# Native (backslash) paths on the command line, as an owner types them in a Windows console.
file(TO_NATIVE_PATH "${W}/live-native" n_out)
file(TO_NATIVE_PATH "${W}/inputs" n_in)
file(TO_NATIVE_PATH "${W}/proj-native" n_proj)
file(TO_NATIVE_PATH "${W}/DefaultLiveSet.als" n_set)
run_owner(ableton_import.cmake ENV ${LIVE_ENV}
    DEFS -DACTION=stage "-DOUT_DIR=${n_out}" "-DDEFAULT_SET=${n_set}" "-DINPUTS=${n_in}" "-DPROJECT_DIR=${n_proj}")
check(live.stage_native_paths 0 "staged script and config.json" PRESENT "${TARGET}/config.json" "${W}/live-native/ableton-stage.json")
run_owner(ableton_import.cmake ENV ${LIVE_ENV} DEFS -DACTION=cleanup "-DOUT_DIR=${n_out}" "-DPROJECT_DIR=${n_proj}")
check(live.cleanup_native_paths 0 "project folder present: false" ABSENT "${TARGET}" "${W}/proj-native" "${REMOTE}")

# ---- GPU console and MIDI device checks (User Story 2, User Story 3) ---------------------------------------------
file(MAKE_DIRECTORY "${W}/emptybuild")
file(MAKE_DIRECTORY "${W}/fakebuild/Release")
if(CMAKE_HOST_WIN32)
    set(EXE_SUFFIX ".exe")
else()
    set(EXE_SUFFIX "")
endif()
file(COPY_FILE "${MG_STANDIN}" "${W}/fakebuild/Release/mg_core_tests${EXE_SUFFIX}")
set(EV "${W}/evidence")
run_owner(gpu_console_check.cmake DEFS -DDRY_RUN=ON "-DBUILD_DIR=${W}/emptybuild" "-DEVIDENCE_ROOT=${EV}")
check(gpu.dry_run 0 "gpu-console-check: DRY RUN OK" ABSENT "${EV}")
run_owner(gpu_console_check.cmake ENV "MG_STANDIN_MARKER=${W}/gpu-dry.marker"
    DEFS -DDRY_RUN=ON "-DBUILD_DIR=${W}/fakebuild" "-DEVIDENCE_ROOT=${EV}")
check(gpu.dry_run_starts_nothing 0 "mg_core_tests" ABSENT "${W}/gpu-dry.marker" "${EV}")
run_owner(gpu_console_check.cmake ENV "SESSIONNAME=RDP-Tcp#0"
    DEFS -DDRY_RUN=ON "-DBUILD_DIR=${W}/emptybuild" "-DEVIDENCE_ROOT=${EV}")
check(gpu.dry_run_remote 0 "would refuse here: (ON|TRUE)" ABSENT "${EV}")
run_owner(gpu_console_check.cmake ENV "SESSIONNAME=RDP-Tcp#0" "MG_STANDIN_MARKER=${W}/gpu-rdp.marker"
    DEFS "-DBUILD_DIR=${W}/fakebuild" "-DEVIDENCE_ROOT=${EV}")
check(gpu.remote_refused 3 "REFUSED" ABSENT "${EV}" "${W}/gpu-rdp.marker")
run_owner(gpu_console_check.cmake DEFS "-DBUILD_DIR=${W}/emptybuild" "-DEVIDENCE_ROOT=${EV}")
check(gpu.not_built 2 "not found" ABSENT "${EV}")
run_owner(gpu_console_check.cmake ENV "MG_STANDIN_MARKER=${W}/gpu-real.marker"
    DEFS "-DBUILD_DIR=${W}/fakebuild" "-DEVIDENCE_ROOT=${EV}")
check(gpu.real_run_looks_up_programs 2 "not found" PRESENT "${W}/gpu-real.marker" ABSENT "${EV}")
run_owner(midi_device_check.cmake DEFS -DDRY_RUN=ON -DKIND=virtual -DROUND_TRIP=ON "-DBUILD_DIR=${W}/emptybuild"
    "-DEVIDENCE_ROOT=${EV}")
check(midi.dry_run 0 "midi-device-check: DRY RUN OK" ABSENT "${EV}")
run_owner(midi_device_check.cmake ENV "MG_STANDIN_MARKER=${W}/midi-dry.marker"
    DEFS -DDRY_RUN=ON "-DBUILD_DIR=${W}/fakebuild" "-DEVIDENCE_ROOT=${EV}")
check(midi.dry_run_starts_nothing 0 "midi-device-check: DRY RUN OK" ABSENT "${W}/midi-dry.marker" "${EV}")
run_owner(midi_device_check.cmake DEFS "-DBUILD_DIR=${W}/emptybuild" "-DEVIDENCE_ROOT=${EV}")
check(midi.not_built 2 "not found" ABSENT "${EV}")
run_owner(midi_device_check.cmake DEFS -DKIND=usb "-DBUILD_DIR=${W}/emptybuild" "-DEVIDENCE_ROOT=${EV}")
check(midi.kind_refused 1 "physical or virtual" ABSENT "${EV}")

if(FAILED GREATER 0)
    message(FATAL_ERROR "owner tools cmake: ${FAILED} of ${TOTAL} cases failed")
endif()
message(NOTICE "owner tools cmake: OK (${TOTAL} cases)")
