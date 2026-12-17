# MG-3634 (F25): CLI half of mcp.chart_cli_parity. Runs the `midigenesis` chart commands on FIXTURE into WORK (each
# command's stdout as NAME.out, stderr as NAME.err, exit code as NAME.rc), then runs the in-process MCP half
# (chart_cli_parity_check), which compares the normalized outcomes.
#   cmake -DEXE=<midigenesis> -DRUNNER=<mg_core_tests> -DROOT=<repo> -DFIXTURE=<funk-002.mgchart> -DWORK=<dir>
#         -P tests/mcp/chart_cli_parity.cmake
cmake_minimum_required(VERSION 3.25)
foreach(v EXE RUNNER ROOT FIXTURE WORK)
    if(NOT DEFINED ${v} OR "${${v}}" STREQUAL "")
        message(FATAL_ERROR "chart_cli_parity.cmake: -D${v}=... is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
function(cli name)
    execute_process(COMMAND "${EXE}" ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 120)
    file(WRITE "${WORK}/${name}.out" "${out}")
    file(WRITE "${WORK}/${name}.err" "${err}")
    file(WRITE "${WORK}/${name}.rc" "${rc}")
endfunction()

execute_process(COMMAND "${EXE}" OUTPUT_VARIABLE usage ERROR_VARIABLE ignored TIMEOUT 60)
file(WRITE "${WORK}/usage.txt" "${usage}")

cli(extract chart-extract "${FIXTURE}" --dialect funk --section 3 --lane BASS --boundary-policy preserve --out "${WORK}/req.json")
cli(write chart-write "${WORK}/req.json" --base "${FIXTURE}" --transpose -12 --note-indices 1)
cli(catalog chart-morph --catalog)
file(READ "${WORK}/req.json" req)
string(JSON req SET "${req}" morph [[{"changes":[{"index":1,"velocity":90}]}]])
file(WRITE "${WORK}/req-morph.json" "${req}")
cli(morph chart-morph "${WORK}/req-morph.json" --base "${FIXTURE}")
cli(export midi-export "${FIXTURE}" --dialect funk --out "${WORK}/cli.mid")
cli(export-credit midi-export "${FIXTURE}" --dialect funk --credit "Parity Test" --out "${WORK}/cli-credit.mid")

# Refusals.
cli(bad-extract chart-extract "${FIXTURE}" --dialect funk --section 999 --lane BASS --boundary-policy preserve)
file(READ "${WORK}/req.json" req)
string(JSON req SET "${req}" path [["C:/Windows/win.ini"]])
file(WRITE "${WORK}/req-path.json" "${req}")
cli(bad-write chart-write "${WORK}/req-path.json" --base "${FIXTURE}")
file(WRITE "${WORK}/broken.mgchart" "TITLE parity\nTHIS IS NOT A CHART\n")
cli(broken-export midi-export "${WORK}/broken.mgchart" --dialect funk --out "${WORK}/broken.mid")

# Size cap: one byte over 262144.
string(REPEAT "#" 262145 pad)
file(WRITE "${WORK}/oversize.mgchart" "${pad}")
cli(oversize-extract chart-extract "${WORK}/oversize.mgchart" --dialect funk --section 1 --lane BASS)
cli(oversize-export midi-export "${WORK}/oversize.mgchart" --dialect funk --out "${WORK}/oversize.mid")

# Experiment status, cancel and resume over synthetic run workspaces (no Python run is started).
set(run "${WORK}/run-running")
file(WRITE "${run}/experiment.json" [[{"run_id":"0123456789abcdef0123456789abcdef","plan":"p"}]])
file(WRITE "${run}/result.json" [[{"schema":"mg.experiment.result/1","run_id":"0123456789abcdef0123456789abcdef","stop":"running","decision":"retain","decisions":[]}]])
set(done "${WORK}/run-retained")
file(WRITE "${done}/experiment.json" [[{"run_id":"fedcba9876543210fedcba9876543210","plan":"p"}]])
file(WRITE "${done}/result.json" [[{"run_id":"fedcba9876543210fedcba9876543210","stop":"round complete","state":"retained","decision":"retain"}]])
set(queued "${WORK}/run-queued")
file(WRITE "${queued}/experiment.json" [[{"run_id":"00000000000000000000000000000124","plan":"p"}]])
cli(exp-status experiment status "${run}")
cli(exp-status-queued experiment status "${queued}")
cli(exp-cancel experiment cancel "${run}")
cli(exp-cancel-done experiment cancel "${done}")
cli(exp-status-none experiment status "${WORK}")
cli(exp-resume-none experiment resume "${WORK}/req.json" --workspace "${WORK}/no-such-run")

# The same commands over lifecycle controller workspaces (MG-3629 run.json), against `lifecycle status|cancel`.
set(life "${WORK}/life-running")
file(WRITE "${life}/run.json" [[{"schema":"mg.experiment.run/1","state":"running","stop":"","nodes":{}}]])
set(lifedone "${WORK}/life-retained")
file(WRITE "${lifedone}/run.json" [[{"schema":"mg.experiment.run/1","state":"retained","stop":"round complete","nodes":{}}]])
cli(life-status experiment status "${life}")
cli(life-status-lifecycle lifecycle status "${life}")
cli(life-cancel experiment cancel "${life}")
file(READ "${life}/cancel" life_cancel)
file(WRITE "${WORK}/life-cancel-file.json" "${life_cancel}")
cli(life-cancel-done experiment cancel "${lifedone}")

execute_process(COMMAND "${RUNNER}" chart_cli_parity_check "${ROOT}" "${WORK}" "${FIXTURE}"
    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 300)
message("${out}${err}")
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "chart_cli_parity_check exited ${rc}")
endif()
