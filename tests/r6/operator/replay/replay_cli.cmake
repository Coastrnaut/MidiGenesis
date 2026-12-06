# MG-740 (R6-185) cli.r6_operator_replay: the end-to-end alias form `studio.py replay <transcript.jsonl>` on a driver
# session (no agent): consent recorded through the wrapper on a project the operator placed in the scratch (budget set
# by the operator), a `song create --provider mock:<script>` step and a `studio run --script` step. The replay is
# `replayed` with every step identical and the script step also checked line by line by `studio replay`. A copy with a
# constructed step naming `--provider claude` (never run: the census refuses it before anything starts) is reported
# `op.replay.provider_refused`. Reports are copied to WORK. `cmake -P` with -DPYTHON -DREPO -DBIN -DWS -DWORK; offline,
# 0 USD; writes only below WORK.
include("${CMAKE_CURRENT_LIST_DIR}/replay_common.cmake")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/prep")
file(COPY_FILE "${REPO}/tests/fixtures/mgl/valid/reference_plan.json" "${WORK}/song.json")
set(SC "${D}/drv/scratch")
file(MAKE_DIRECTORY "${SC}")

# Operator preparation (not recorded): the project, its budget, the brief and the mock script (authored reply = the
# offline plan of the same brief).
function(mg_rp_ws label)
    execute_process(COMMAND "${WS}" ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 300)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "preparation ${label} exited ${rc}: ${out}${err}")
    endif()
endfunction()
mg_rp_ws(import import "${WORK}/song.json" --into "${SC}/proj" --json)
mg_rp_ws(budget studio budget set --project "${SC}/proj" --session studio --max-requests 4 ${MG_RP_CLOCK} --json)
file(WRITE "${SC}/brief.json" "{\"schema\":\"mg.composer.brief/1\",\"prompt\":\"a calm piano piece in D minor at 90 bpm\"}")
file(COPY_FILE "${SC}/brief.json" "${WORK}/prep/brief.json")
execute_process(COMMAND "${WS}" studio song create --brief brief.json --until generate --seed 5
                        --clock 2026-01-01T00:00:00Z --plan-out plan.mgl --overwrite --input "${WORK}/song.json" --json
                WORKING_DIRECTORY "${WORK}/prep" RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET TIMEOUT 300)
if(NOT rc EQUAL 0 OR NOT EXISTS "${WORK}/prep/plan.mgl")
    message(FATAL_ERROR "preparation: the offline plan for the mock reply failed (${rc})")
endif()
file(WRITE "${WORK}/prep/mock.py" [=[
import json, sys
reply = open(sys.argv[1], encoding="utf-8").read()
script = {"format": "mg.mock_script", "version": 1, "name": "op-replay",
          "replies": {"format": "mg.authored_replies", "version": 1, "replies": [{"text": json.dumps({"mgl": reply})}]}}
open(sys.argv[2], "w", encoding="utf-8").write(json.dumps(script, sort_keys=True))
]=])
execute_process(COMMAND "${PYTHON}" -I "${WORK}/prep/mock.py" "${WORK}/prep/plan.mgl" "${SC}/m.mock.json" RESULT_VARIABLE rc)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "preparation: mock script not written")
endif()

# The recorded driver session (relative paths: the children run in the scratch).
set(S --session drv --sessions "${D}" --root "${WORK}")
mg_op(c studio consent record --project proj --scope mock --i-agree ${MG_RP_CLOCK} ${S} --bin "${BIN}")
mg_op_expect(c 0 completed "op studio consent record --i-agree")
mg_op(m studio song create --brief brief.json --until generate --project proj --provider mock:m.mock.json
      --clock 2026-01-01T00:01:00Z --seed 7 ${S})
mg_op_expect(m 0 completed "op studio song create with the mock provider")
string(JSON is_mock ERROR_VARIABLE jerr GET "${m_OUT}" result envelope result provider is_mock)
mg_rp_check("the recorded step ran the mock arm" "${is_mock}" "ON")
mg_rp_seq(seq_mock "${D}/drv/transcript.jsonl" "mock:m\\.mock\\.json")
file(WRITE "${SC}/script.jsonl" "{\"command\":\"info\"}\n{\"command\":\"analyze\",\"params\":{}}\n")  # placed later
mg_op(r studio run --script script.jsonl --transcript t.jsonl --input "${WORK}/song.json" ${MG_RP_CLOCK} ${S})
mg_op_expect(r 0 completed "op studio run --script")
mg_rp_seq(seq_run "${D}/drv/transcript.jsonl" "\"run\",\"--script\"")

# Agent-free replay through the alias form.
execute_process(COMMAND "${PYTHON}" -I "${MG_OP_STUDIO}" replay "${D}/drv/transcript.jsonl" --fresh "${WORK}/fresh"
                RESULT_VARIABLE a_CODE OUTPUT_VARIABLE a_OUT ERROR_VARIABLE a_ERR TIMEOUT 900)
mg_op_expect(a 0 replayed "alias replay of the driver session")
mg_rp_get(evidence a identity_evidence)
mg_rp_check("identity_evidence" "${evidence}" "ON")
mg_rp_step(st a ${seq_mock})
string(JSON v ERROR_VARIABLE jerr GET "${st}" verdict)
mg_rp_check("mock step verdict" "${v}" "identical")
mg_rp_step(st a ${seq_run})
string(JSON v ERROR_VARIABLE jerr GET "${st}" verdict)
mg_rp_check("script step verdict" "${v}" "identical")
string(JSON so ERROR_VARIABLE jerr GET "${st}" script_replay outcome)
mg_rp_check("studio replay of the script transcript" "${so}" "identical")
string(JSON n_inputs ERROR_VARIABLE jerr LENGTH "${a_OUT}" result inputs)
if(NOT n_inputs GREATER_EQUAL 4)
    mg_op_fail("${n_inputs} operator-placed inputs, expected at least 4 (project, brief, mock script, script)")
endif()
file(COPY_FILE "${WORK}/fresh/replay-report.json" "${WORK}/replay-report.json")

# Provider census: a constructed step naming --provider claude (appended, chain re-linked) is refused before it runs.
mg_tr_copy(drv census)
mg_tr_lines(lines "${D}/census/transcript.jsonl")
list(LENGTH lines n)
math(EXPR np1 "${n} + 1")
math(EXPR im "${seq_mock} - 1")
list(GET lines ${im} mock_line)
string(REPLACE "\"mock:m.mock.json\"" "\"claude\"" claude_line "${mock_line}")
string(REGEX REPLACE "\"seq\":[0-9]+," "\"seq\":${np1}," claude_line "${claude_line}")
list(APPEND lines "${claude_line}")
mg_tr_write("${D}/census" ${lines})
mg_rp_relink("${D}/census")
mg_op_children(before "${D}/census/transcript.jsonl")
execute_process(COMMAND "${PYTHON}" -I "${MG_OP_STUDIO}" replay "${D}/census/transcript.jsonl" --fresh "${WORK}/fresh-census"
                RESULT_VARIABLE p_CODE OUTPUT_VARIABLE p_OUT ERROR_VARIABLE p_ERR TIMEOUT 900)
mg_op_expect(p 0 replay_mismatch "replay with a step naming another provider")
mg_rp_get(first p first_mismatch)
mg_rp_check("census first_mismatch" "${first}" "${np1}")
mg_rp_step(st p ${np1})
string(JSON v ERROR_VARIABLE jerr GET "${st}" verdict)
string(JSON code ERROR_VARIABLE jerr GET "${st}" code)
mg_rp_check("claude step verdict" "${v}" "refused")
mg_rp_check("claude step code" "${code}" "op.replay.provider_refused")
mg_rp_step(st p ${seq_mock})
string(JSON v ERROR_VARIABLE jerr GET "${st}" verdict)
mg_rp_check("mock step verdict in the census copy" "${v}" "identical")
mg_tr_lines(after_lines "${D}/census/transcript.jsonl")
foreach(l IN LISTS after_lines)
    if(l MATCHES "\"verb\":\"replay\"" AND l MATCHES "\"claude\"")
        mg_op_fail("a replay child ran the claude step")
    endif()
endforeach()
file(COPY_FILE "${WORK}/fresh-census/replay-report.json" "${WORK}/replay-report-census.json")

mg_op_report(cli.r6_operator_replay "mock and script steps identical, script transcript identical, claude step refused by the census")
