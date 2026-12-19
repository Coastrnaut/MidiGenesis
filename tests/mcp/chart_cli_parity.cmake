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
    # Raw bytes to files: captured variables would be decoded with the console code page on Windows.
    execute_process(COMMAND "${EXE}" ${ARGN} RESULT_VARIABLE rc OUTPUT_FILE "${WORK}/${name}.out" ERROR_FILE "${WORK}/${name}.err"
        TIMEOUT 120)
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
# MG-3765: a section selector, and one past the matches (a bad argument).
cli(sel-extract chart-extract "${FIXTURE}" --dialect funk --section "refrain[last]" --lane BASS --boundary-policy preserve)
cli(bad-sel chart-extract "${FIXTURE}" --dialect funk --section "refrain[9]" --lane BASS --boundary-policy preserve)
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
# MG-3714: midi-export reads charts up to 16 MiB (imported songs), so its cap case is one byte over 16777216.
string(REPEAT "#" 262144 block)
string(REPEAT "${block}" 64 bigpad)
unset(block)
file(WRITE "${WORK}/oversize-export.mgchart" "${bigpad}#")
unset(bigpad)
cli(oversize-export midi-export "${WORK}/oversize-export.mgchart" --dialect funk --out "${WORK}/oversize.mid")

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

# A lifecycle plan given to `experiment` runs as `lifecycle run` (same result.json); the revisions commands.
file(MAKE_DIRECTORY "${WORK}/obs")
string(SHA256 PS "parent-source")
string(SHA256 PM "parent-midi")
string(SHA256 IA "input-a")
string(SHA256 MA "midi-a")
set(obs_a "{\"schema\":\"mg.experiment.observation/1\",\"input_sha256\":\"${IA}\",\"state\":\"completed\",\"scored\":true,\"chart\":0.79768,\"midi\":0.79,\"chart_delta\":-0.01256,\"midi_delta\":-0.01,\"eligible\":false,\"strict\":false,\"source_sha256\":\"${MA}\",\"midi_sha256\":\"${MA}\",\"predicates\":[\"scored\",\"loss\"]}")
file(WRITE "${WORK}/obs/${IA}.json" "${obs_a}")
set(lplan "{\"schema\":\"mg.experiment.controller/1\",\"title\":\"124\",\"question\":\"parity\",\"parent\":{\"source_sha256\":\"${PS}\",\"midi_sha256\":\"${PM}\"},\"steps\":[{\"id\":\"single_a\",\"input_sha256\":\"${IA}\"}]}")
file(WRITE "${WORK}/lplan.json" "${lplan}")
cli(life-run-experiment experiment "${WORK}/lplan.json" --workspace "${WORK}/lw1" --observations "${WORK}/obs")
cli(life-run-lifecycle lifecycle run "${WORK}/lplan.json" --workspace "${WORK}/lw2" --observations "${WORK}/obs")
set(store "${WORK}/store")
file(MAKE_DIRECTORY "${store}")
cli(rev-usage revisions)
cli(rev-scan revisions "${store}" scan)
cli(rev-show-missing revisions "${store}" show 0000000000000000000000000000000000000000000000000000000000000000)
cli(rev-pointer revisions "${store}" pointer 124)
cli(rev-promote-nolease revisions "${store}" promote 124 abc --parent def --generation 0 --holder me)
cli(rev-lease revisions "${store}" lease 124 --holder me)
cli(rev-lease-other revisions "${store}" lease 124 --holder other)
cli(rev-rollback-none revisions "${store}" rollback 124 --generation 0 --holder me)
cli(rev-release revisions "${store}" release 124 --holder me)

# The review stdio adapter runs the same lifecycle plan from inline observations (needs Python; skipped without it).
if(PYTHON)
    file(MAKE_DIRECTORY "${WORK}/handoff")
    get_filename_component(bin "${EXE}" DIRECTORY)
    file(WRITE "${WORK}/adapter-run.jsonl" "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"tools/call\",\"params\":{\"name\":\"chart.experiment\",\"arguments\":{\"action\":\"run\",\"plan\":${lplan},\"inputs\":{\"observations\":{\"${IA}\":${obs_a}}}}}}\n")
    execute_process(COMMAND "${PYTHON}" -I -B "${ROOT}/scripts/experiments/review/morph_stdio.py" --bin-dir "${bin}" --handoff-root "${WORK}/handoff"
        INPUT_FILE "${WORK}/adapter-run.jsonl" OUTPUT_FILE "${WORK}/adapter-run.out" ERROR_FILE "${WORK}/adapter-run.err" TIMEOUT 300)
    file(GLOB adapter_runs LIST_DIRECTORIES true "${WORK}/handoff/experiment-*")
    list(LENGTH adapter_runs n)
    if(n EQUAL 1 AND EXISTS "${adapter_runs}/result.json" AND EXISTS "${adapter_runs}/run.json")
        file(COPY_FILE "${adapter_runs}/result.json" "${WORK}/adapter-result.json")
        file(COPY_FILE "${adapter_runs}/run.json" "${WORK}/adapter-runrec.json")
        cli(adapter-status experiment status "${adapter_runs}")
    endif()
endif()

execute_process(COMMAND "${RUNNER}" chart_cli_parity_check "${ROOT}" "${WORK}" "${FIXTURE}"
    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 300)
message("${out}${err}")
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "chart_cli_parity_check exited ${rc}")
endif()
