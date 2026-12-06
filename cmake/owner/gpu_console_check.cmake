# MG-429 / MG-544 hardware OpenGL check, run by the owner at the PHYSICAL CONSOLE of a machine with a GPU driver
# (MG-865, R6-289; successor of scripts/owner/gpu-console-check.ps1).
#
#   cmake [-DBUILD_DIR=build/windows-msvc] [-DEVIDENCE_ROOT=.autonomy/evidence] [-DFRAMES=60] [-DBUDGET_FRAMES=120]
#         [-DBUDGET_RUNS=3] [-DDRY_RUN=ON] -P cmake/owner/gpu_console_check.cmake
#
# Refuses to run in a Remote Desktop session (session name RDP-*): Remote Desktop gives Qt only a software OpenGL, so
# the result would not be hardware evidence (exit 3, before any program is looked up or started). Then runs, on the
# real windows platform plugin, through the consolidated Release test runners:
#   - roll_render_bench --frames <FRAMES>   (raster vs OpenGL paint of the same draw list, image comparison)
#   - test_layered_roll_accel               (refusal rules, hit-test parity, context-loss fallback)
#   - frame_budget_bench --frames <BUDGET_FRAMES> --runs <BUDGET_RUNS>, then mg_repo_check frame-budget --record
# QT_OPENGL=desktop is set so Qt uses the installed GPU driver and never silently loads its software fallback; a
# software renderer reported by the benchmark (llvmpipe, softpipe, GDI Generic, Basic Render, SwiftShader, WARP) is
# labelled software_gl and is NOT hardware evidence. OS and CPU come from CMake's host query; the GPU and driver are
# read from the renderer line the benchmark prints (no operating-system query).
# Evidence: .autonomy/evidence/MG-429/owner-<UTC timestamp>/ (summary.md, raw logs, frame-budget.json). Nothing is
# downloaded, installed or changed on the system. DRY_RUN=ON prints the plan and the session facts, starts nothing,
# writes nothing (also allowed over Remote Desktop). Tools not built: exit 2.
#
# What it proves: how the accelerated roll path performs and renders on this GPU and driver, measured, not assumed.
# What it does not prove: other GPUs or drivers, presentation latency (compositor/display), or any listening result.
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
include("${CMAKE_CURRENT_LIST_DIR}/owner_common.cmake")

owner_bool(DRY_RUN "${DRY_RUN}")
owner_paths(BUILD_DIR EVIDENCE_ROOT)
if(NOT DEFINED BUILD_DIR OR BUILD_DIR STREQUAL "")
    set(BUILD_DIR "${OWNER_REPO_ROOT}/build/windows-msvc")
endif()
if(NOT DEFINED EVIDENCE_ROOT)
    set(EVIDENCE_ROOT "")
endif()
foreach(v FRAMES:60 BUDGET_FRAMES:120 BUDGET_RUNS:3)
    string(REPLACE ":" ";" kv "${v}")
    list(GET kv 0 k)
    list(GET kv 1 d)
    if(NOT DEFINED ${k} OR "${${k}}" STREQUAL "")
        set(${k} ${d})
    endif()
endforeach()

set(session "$ENV{SESSIONNAME}")
if(session MATCHES "^RDP-")
    set(remote ON)
    set(session_label "REMOTE DESKTOP")
else()
    set(remote OFF)
    set(session_label "local console")
endif()
cmake_host_system_information(RESULT os_name QUERY OS_NAME)
cmake_host_system_information(RESULT os_release QUERY OS_RELEASE)
cmake_host_system_information(RESULT os_version QUERY OS_VERSION)
cmake_host_system_information(RESULT cpu QUERY PROCESSOR_DESCRIPTION)
string(STRIP "${cpu}" cpu)
set(os "${os_name} ${os_release} ${os_version}")

owner_say("MG-429 GPU console check")
owner_say("Session: SESSIONNAME='${session}' -> ${session_label}")
owner_say("OS: ${os}")
owner_say("CPU: ${cpu}")
owner_say("GPU and driver: from the renderer line of roll_render_bench (no operating-system query)")
set(programs roll_render_bench test_layered_roll_accel frame_budget_bench)

if(DRY_RUN)
    owner_say("DRY RUN: would refuse here: ${remote}")
    owner_redact(b "${BUILD_DIR}")
    owner_say("DRY RUN: build folder ${b}")
    owner_find_runners(runners "${BUILD_DIR}")
    if(runners)
        foreach(r IN LISTS runners)
            owner_redact(rr "${r}")
            owner_say("DRY RUN: Release runner ${rr}")
        endforeach()
        owner_say("DRY RUN: would look up ${programs} in these runners (--list, at run time only)")
    else()
        owner_say("DRY RUN: ${programs}: not built (build Release first)")
    endif()
    owner_say("DRY RUN: would set QT_OPENGL=desktop and QT_QPA_PLATFORM=windows, write .autonomy/evidence/MG-429/owner-<timestamp>/")
    owner_say("gpu-console-check: DRY RUN OK")
    owner_exit(0)
endif()

if(remote)
    owner_say("REFUSED: this is a Remote Desktop session. Remote Desktop provides only a software OpenGL renderer, so the")
    owner_say("result would not be hardware evidence. Sign in at the machine's own keyboard and screen and run this again.")
    owner_exit(3)
endif()
owner_find_program(bench_exe "${BUILD_DIR}" roll_render_bench)
if(bench_exe STREQUAL "")
    owner_redact(b "${BUILD_DIR}")
    owner_say("Release tools not found under ${b} (roll_render_bench not found). Build first:")
    owner_say("  cmake --preset windows-msvc; cmake --build --preset windows-msvc-release -j 16")
    owner_exit(2)
endif()

owner_utc_stamp(stamp)
owner_evidence_dir(out MG-429 "${EVIDENCE_ROOT}" "${stamp}")
set(log "${out}/console.log")
execute_process(COMMAND git -C "${OWNER_REPO_ROOT}" rev-parse HEAD OUTPUT_VARIABLE commit ERROR_QUIET
    OUTPUT_STRIP_TRAILING_WHITESPACE TIMEOUT 60)
string(TIMESTAMP now "%Y-%m-%dT%H:%M:%SZ" UTC)
owner_log("${log}" "# MG-429 GPU console check ${now} at commit ${commit}")
owner_log("${log}" "session: SESSIONNAME=${session} (local console)")
owner_log("${log}" "os: ${os}")
owner_log("${log}" "cpu: ${cpu}")

# Environment of every benchmark: the real windows platform plugin and the installed GPU driver.
owner_qt_bin(qt_bin "${BUILD_DIR}")
set(ENV{QT_QPA_PLATFORM} "windows")
set(ENV{QT_OPENGL} "desktop")
if(NOT qt_bin STREQUAL "")
    set(ENV{PATH} "${qt_bin}${OWNER_PATH_SEP}$ENV{PATH}")
    set(ENV{QT_PLUGIN_PATH} "${qt_bin}/../plugins")
endif()

function(owner_run_benchmarks)
    set(renderer "unknown")
    set(s_bench "not built")
    set(s_accel "not built")
    set(s_budget "not built")
    # roll_render_bench
    owner_log("${log}" "## roll_render_bench --frames ${FRAMES} (windows platform)")
    owner_run(rc text 1800 "${bench_exe}" roll_render_bench --frames ${FRAMES})
    owner_redact(red "${text}")
    file(WRITE "${out}/roll-render-bench.log" "${red}")
    owner_log("${log}" "${text}")
    set(s_bench "exit ${rc}")
    if(text MATCHES "renderer ([^,\n]+)")
        string(STRIP "${CMAKE_MATCH_1}" renderer)
    endif()
    # test_layered_roll_accel
    owner_find_program(accel_exe "${BUILD_DIR}" test_layered_roll_accel)
    if(NOT accel_exe STREQUAL "")
        owner_log("${log}" "## test_layered_roll_accel (windows platform)")
        owner_run(rc text 900 "${accel_exe}" test_layered_roll_accel)
        owner_redact(red "${text}")
        file(WRITE "${out}/layered-roll-accel.log" "${red}")
        owner_log("${log}" "${text}")
        set(s_accel "exit ${rc}")
    endif()
    # frame_budget_bench and its checker
    owner_find_program(fb_exe "${BUILD_DIR}" frame_budget_bench)
    if(NOT fb_exe STREQUAL "")
        set(report "${out}/frame-budget.json")
        owner_log("${log}" "## frame_budget_bench --frames ${BUDGET_FRAMES} --runs ${BUDGET_RUNS} (windows platform)")
        owner_run(rc text 1800 "${fb_exe}" frame_budget_bench --out "${report}" --frames ${BUDGET_FRAMES}
            --runs ${BUDGET_RUNS})
        owner_redact(red "${text}")
        file(WRITE "${out}/frame-budget.log" "${red}")
        owner_log("${log}" "${text}")
        set(s_budget "exit ${rc}")
        # MG-852: the report checker is mg_repo_check frame-budget (was scripts/frame_budget_check.py).
        find_program(repo_check NAMES mg_repo_check PATHS "${BUILD_DIR}/Release" "${BUILD_DIR}"
            NO_DEFAULT_PATH NO_CACHE)
        if(repo_check AND EXISTS "${report}")
            owner_run(crc ctext 120 "${repo_check}" frame-budget --root "${OWNER_REPO_ROOT}" "${report}" --record)
            string(STRIP "${ctext}" ctext)
            owner_log("${log}" "frame_budget_check --record: exit ${crc} ${ctext}")
            string(APPEND s_budget "; checker exit ${crc}")
        endif()
    endif()
    set(renderer "${renderer}" PARENT_SCOPE)
    set(s_bench "${s_bench}" PARENT_SCOPE)
    set(s_accel "${s_accel}" PARENT_SCOPE)
    set(s_budget "${s_budget}" PARENT_SCOPE)
endfunction()

owner_run_benchmarks()

if(renderer MATCHES "llvmpipe|softpipe|GDI Generic|Basic Render|SwiftShader|WARP")
    set(label "software_gl (NOT hardware evidence)")
elseif(renderer STREQUAL "unknown")
    set(label "renderer not reported (no OpenGL context?)")
else()
    set(label "hardware GL")
endif()
set(md "# MG-429 GPU console check (owner run)\n\n- Commit: ${commit}\n- Session: local console (SESSIONNAME=${session})\n")
string(APPEND md "- OS: ${os}\n- CPU: ${cpu}\n")
string(APPEND md "- OpenGL renderer reported by the benchmark: ${renderer} -> ${label}\n")
string(APPEND md "- roll_render_bench: ${s_bench}; test_layered_roll_accel: ${s_accel}; frame_budget_bench: ${s_budget}\n\n")
string(APPEND md "Raw output: roll-render-bench.log, layered-roll-accel.log, frame-budget.log, frame-budget.json, console.log.\n")
string(APPEND md "Not covered: other GPUs/drivers, presentation latency, listening. Read the numbers in the logs; nothing is inferred.\n")
owner_redact(md "${md}")
file(WRITE "${out}/summary.md" "${md}")
owner_redact(o "${out}")
owner_say("")
owner_say("Evidence written to ${o}")
owner_say("gpu-console-check: DONE (${label})")
owner_exit(0)
