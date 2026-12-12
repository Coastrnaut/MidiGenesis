# MG-683 cli.r6_journeys: end-to-end Round 6 journeys through the real executables, offline (cmake -P).
#  - cli: brief main-01 -> plan lint -> plan apply -> song.mid -> adherence -> screen -> reproduce -> song.mgproj ->
#         export report (workspace A); offline compose -> promote preview -> promote into main (workspace B);
#  - mcp: song.info, mgl.lint, plan.replay, song.compose_draft (phase 1), song.info (phase 2), song.promote preview
#         (phase 3), song.promote apply and song.info (phase 4) on workspace C through the stdio server;
#  - each step is reduced to `<step> <field>=<value>` lines of deterministic fields and compared with
#    tests/journeys/r6/goldens/<journey>.txt; cross-path equalities and provider calls 0 are asserted;
#  - every run self-tests the comparison with one planted changed golden value.
# Inputs: -DWS=<midigenesis_ws> -DMCP=<midigenesis_ws_mcp> -DLEGACY=<midigenesis> -DREPO=<source root> -DWORK=<dir>
# Optional -DUPDATE_GOLDENS=ON rewrites both goldens (direct runs only; the CTest registration never passes it).
# Evidence: <WORK>/cli-transcript.txt and <WORK>/mcp-transcript.txt.
cmake_minimum_required(VERSION 3.25)

foreach(_v WS MCP LEGACY REPO WORK)
    if(NOT DEFINED ${_v} OR "${${_v}}" STREQUAL "")
        message(FATAL_ERROR "r6_journeys: -D${_v}= is required")
    endif()
endforeach()

set(_seed 20261203)
set(_fix "${REPO}/tests/fixtures/r6/main")
set(_plan "${_fix}/songs/main-01.mgl")
set(_targets "${_fix}/sidecars/main-01.targets.json")
set(_refs "${REPO}/tests/fixtures/r6_screen/refs.json")
set(_golden_dir "${REPO}/tests/journeys/r6/goldens")
get_filename_component(_bin_dir "${WS}" DIRECTORY)
# The plan file's own sha256 depends on the checkout's line endings, so goldens carry a placeholder for it and the real
# value is checked against the file.
file(SHA256 "${_plan}" _plan_file_sha)

file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

set(_errors 0)
set(_clock_second 0)

# ---- helpers ----
function(_jr_redact text out_var)
    string(REPLACE "${WORK}" "<work>" text "${text}")
    string(REPLACE "${REPO}" "<repo>" text "${text}")
    string(REPLACE "${_bin_dir}" "<bin>" text "${text}")
    string(REPLACE "${_plan_file_sha}" "<plan-file-sha256>" text "${text}")
    set(${out_var} "${text}" PARENT_SCOPE)
endfunction()

# Appends one summary line of a journey step (also to the transcript).
function(_jr_line journey step field value)
    _jr_redact("${value}" value)
    string(REPLACE ";" "," value "${value}")
    set_property(GLOBAL APPEND PROPERTY JR_${journey}_LINES "${step} ${field}=${value}")
    set_property(GLOBAL APPEND PROPERTY JR_${journey}_TRANSCRIPT "  ${field}=${value}")
endfunction()

function(_jr_note journey text)
    _jr_redact("${text}" text)
    set_property(GLOBAL APPEND PROPERTY JR_${journey}_TRANSCRIPT "${text}")
endfunction()

function(_jr_write_transcripts)
    foreach(_j cli mcp)
        get_property(_t GLOBAL PROPERTY JR_${_j}_TRANSCRIPT)
        string(REPLACE ";" "\n" _t "${_t}")
        file(WRITE "${WORK}/${_j}-transcript.txt" "# MG-683 r6_journeys ${_j} transcript (paths redacted)\n${_t}\n")
    endforeach()
endfunction()

# A step whose exit differs from the expected one stops the journey: later steps depend on it.
function(_jr_stop journey step text)
    _jr_note(${journey} "error: journey ${journey} step ${step}: ${text}")
    _jr_write_transcripts()
    _jr_redact("${text}" text)
    message(FATAL_ERROR "error: journey ${journey} step ${step}: ${text}\nr6_journeys: FAILED (journey ${journey} stopped at ${step})")
endfunction()

# Windows start failures under machine load (chore C8, 2026-12-06): a child that ends with 0xC0000142
# (STATUS_DLL_INIT_FAILED) or 0xC000012D (STATUS_COMMITMENT_LIMIT) and printed nothing never ran its own code, so it
# is started again, at most 3 starts in all (as the MG-966 subprocess helper tests/harness/subprocess.cpp does).
# cli.r6_journeys failed
# under parallel ctest and build load and passed alone. Any other exit, or a start failure after output, is kept.
set(_JR_START_FAILURE "^Exit code 0[xX][cC]000(0142|012[dD])$")

# Runs one command; records `exit` and stops the journey on an unexpected exit code. Sets <out_var> to stdout.
function(_jr_run journey step expect out_var)
    list(JOIN ARGN " " _cmd)
    _jr_note(${journey} "${step}: ${_cmd}")
    foreach(_start 1 2 3)
        execute_process(COMMAND ${ARGN} OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc)
        if(NOT "${_rc}" MATCHES "${_JR_START_FAILURE}" OR NOT "${_out}${_err}" STREQUAL "")
            break()
        endif()
        message("[start failure] journey ${journey} step ${step}: ${_rc} on start ${_start}")
    endforeach()
    string(REPLACE "\r\n" "\n" _out "${_out}")
    _jr_line(${journey} ${step} exit "${_rc}")
    if(NOT "${_rc}" STREQUAL "${expect}")
        string(STRIP "${_err}" _err)
        _jr_stop(${journey} ${step} "exit ${_rc}, expected ${expect}: ${_err}")
    endif()
    set(${out_var} "${_out}" PARENT_SCOPE)
endfunction()

# Studio command with its own fixed clock (event ids derive from clock and seed and must not collide).
macro(_jr_studio journey step project out_var)
    math(EXPR _clock_second "${_clock_second} + 1")
    if(_clock_second LESS 10)
        set(_clock "2026-01-01T00:00:0${_clock_second}Z")
    else()
        set(_clock "2026-01-01T00:00:${_clock_second}Z")
    endif()
    _jr_run(${journey} ${step} 0 ${out_var} "${WS}" studio ${ARGN} --project "${project}" --clock ${_clock}
        --seed ${_seed} --json)
endmacro()

# Reads a JSON value; a missing member stops the journey naming the path.
function(_jr_get journey step json out_var)
    string(JSON _v ERROR_VARIABLE _e GET "${json}" ${ARGN})
    if(_e)
        _jr_stop(${journey} ${step} "missing ${ARGN}: ${_e}")
    endif()
    set(${out_var} "${_v}" PARENT_SCOPE)
endfunction()

# Records each listed member (path elements joined by '.') of a JSON object as a summary line.
function(_jr_fields journey step json)
    foreach(_path IN LISTS ARGN)
        string(REPLACE "." ";" _elems "${_path}")
        _jr_get(${journey} ${step} "${json}" _v ${_elems})
        _jr_line(${journey} ${step} ${_path} "${_v}")
    endforeach()
endfunction()

function(_jr_expect journey step what got want)
    if(NOT "${got}" STREQUAL "${want}")
        _jr_stop(${journey} ${step} "${what}: got ${got}, expected ${want}")
    endif()
endfunction()

function(_jr_cross name got want)
    _jr_redact("${got}" _g)
    _jr_redact("${want}" _w)
    if("${got}" STREQUAL "${want}" AND NOT "${got}" STREQUAL "")
        set_property(GLOBAL APPEND PROPERTY JR_CROSS_OK "${name}")
        _jr_note(mcp "cross-path ${name}: equal (${_g})")
    else()
        _jr_note(mcp "cross-path ${name}: differ (${_g} vs ${_w})")
        message(STATUS "error: cross-path ${name}: got ${_g}, expected ${_w}")
        set_property(GLOBAL APPEND PROPERTY JR_CROSS_FAIL "${name}")
    endif()
endfunction()

# Compares actual lines with golden lines; names journey, step and field of each difference.
function(_jr_compare journey actual golden out_var)
    set(_msgs "")
    list(LENGTH actual _na)
    list(LENGTH golden _ng)
    set(_n ${_na})
    if(_ng GREATER _n)
        set(_n ${_ng})
    endif()
    if(_n GREATER 0)
        math(EXPR _last "${_n} - 1")
        foreach(_i RANGE ${_last})
            set(_a "<none>")
            set(_g "<none>")
            if(_i LESS _na)
                list(GET actual ${_i} _a)
            endif()
            if(_i LESS _ng)
                list(GET golden ${_i} _g)
            endif()
            if(NOT _a STREQUAL _g)
                set(_ref "${_a}")
                if(_ref STREQUAL "<none>")
                    set(_ref "${_g}")
                endif()
                string(REGEX REPLACE "^([^ ]+) ([^=]+)=.*$" "\\1" _s "${_ref}")
                string(REGEX REPLACE "^([^ ]+) ([^=]+)=.*$" "\\2" _f "${_ref}")
                string(REGEX REPLACE "^[^=]*=" "" _av "${_a}")
                string(REGEX REPLACE "^[^=]*=" "" _gv "${_g}")
                list(APPEND _msgs "journey ${journey} step ${_s} field ${_f}: got ${_av}, golden ${_gv}")
            endif()
        endforeach()
    endif()
    set(${out_var} "${_msgs}" PARENT_SCOPE)
endfunction()

# JSON string escape for MCP request files.
function(_jr_json_string text out_var)
    string(REPLACE "\\" "\\\\" text "${text}")
    string(REPLACE "\"" "\\\"" text "${text}")
    string(REPLACE "\r" "\\r" text "${text}")
    string(REPLACE "\n" "\\n" text "${text}")
    string(REPLACE "\t" "\\t" text "${text}")
    set(${out_var} "\"${text}\"" PARENT_SCOPE)
endfunction()

# Runs one MCP server phase over stdio with a fixed request file (requests are JSON lines).
function(_jr_mcp_phase phase project requests out_var)
    set(_init "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{\"protocolVersion\":\"2025-06-18\",\"capabilities\":{},\"clientInfo\":{\"name\":\"r6-journeys\",\"version\":\"1\"}}}\n{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"}\n")
    file(WRITE "${WORK}/mcp-phase${phase}-requests.jsonl" "${_init}${requests}")
    _jr_note(mcp "phase ${phase}: midigenesis_ws_mcp --workspace <work>/C --grant-propose --grant-merge main < mcp-phase${phase}-requests.jsonl")
    foreach(_start 1 2 3)  # start failures only, see _JR_START_FAILURE
        execute_process(COMMAND "${MCP}" --workspace "${project}" --grant-propose --grant-merge main
            INPUT_FILE "${WORK}/mcp-phase${phase}-requests.jsonl" OUTPUT_VARIABLE _out ERROR_VARIABLE _err RESULT_VARIABLE _rc)
        if(NOT "${_rc}" MATCHES "${_JR_START_FAILURE}" OR NOT "${_out}${_err}" STREQUAL "")
            break()
        endif()
        message("[start failure] mcp phase ${phase}: ${_rc} on start ${_start}")
    endforeach()
    file(WRITE "${WORK}/mcp-phase${phase}-responses.jsonl" "${_out}")
    if(NOT _rc EQUAL 0)
        _jr_stop(mcp phase${phase} "server exit ${_rc}: ${_err}")
    endif()
    set(${out_var} "${_out}" PARENT_SCOPE)
endfunction()

# The tools/call answer with id <id>: records isError and returns structuredContent (or the error text).
function(_jr_mcp_result responses step id out_var)
    _jr_note(mcp "${step}: tools/call id ${id}")
    string(REGEX MATCH "{\"id\":${id},[^\n]*" _line "${responses}")
    if(_line STREQUAL "")
        _jr_stop(mcp ${step} "no answer with id ${id}")
    endif()
    _jr_get(mcp ${step} "${_line}" _is result isError)
    _jr_line(mcp ${step} isError "${_is}")
    if(_is)
        _jr_get(mcp ${step} "${_line}" _text result content 0 text)
        _jr_stop(mcp ${step} "tool error: ${_text}")
    endif()
    _jr_get(mcp ${step} "${_line}" _sc result structuredContent)
    set(${out_var} "${_sc}" PARENT_SCOPE)
endfunction()

# Head revision of a named branch in a song.info / branch list answer.
function(_jr_branch_head journey step json out_var)
    set(_list ${ARGN})
    list(POP_BACK _list _name)
    string(JSON _n LENGTH "${json}" ${_list})
    set(_head "")
    if(_n GREATER 0)
        math(EXPR _last "${_n} - 1")
        foreach(_i RANGE ${_last})
            string(JSON _bn GET "${json}" ${_list} ${_i} name)
            if(_bn STREQUAL _name)
                string(JSON _head GET "${json}" ${_list} ${_i} head)
            endif()
        endforeach()
    endif()
    if(_head STREQUAL "")
        _jr_stop(${journey} ${step} "no branch named ${_name}")
    endif()
    set(${out_var} "${_head}" PARENT_SCOPE)
endfunction()

set(_provider_calls_seen 0)

# ======================= command-line journey =======================
set(_A "${WORK}/A")
_jr_run(cli a-create 0 _o "${WS}" create "${_A}" --title J1 --json)

_jr_studio(cli a-info "${_A}" _o info)
_jr_fields(cli a-info "${_o}" ok result.head.content_hash result.head.sequence)
_jr_get(cli a-info "${_o}" _a_head result head revision)

_jr_studio(cli a-plan-lint "${_A}" _o plan lint --mgl "${_plan}")
_jr_fields(cli a-plan-lint "${_o}" ok result.errors result.warnings result.sha256)

_jr_studio(cli a-plan-apply "${_A}" _o plan apply --mgl "${_plan}" --base-revision ${_a_head})
_jr_fields(cli a-plan-apply "${_o}" ok content_hash)

_jr_studio(cli a-song-mid "${_A}" _o snapshot --out "${WORK}/A-song.mid")
_jr_fields(cli a-song-mid "${_o}" ok result.notes result.tracks result.score_hash result.output.sha256)
file(SHA256 "${WORK}/A-song.mid" _mid_sha)
_jr_get(cli a-song-mid "${_o}" _v result output sha256)
_jr_expect(cli a-song-mid "written file sha256" "${_mid_sha}" "${_v}")

_jr_studio(cli a-adherence "${_A}" _o adherence --plan "${_plan}" --brief "${_targets}")
_jr_fields(cli a-adherence "${_o}" ok result.outcome)
string(JSON _nf LENGTH "${_o}" result failed_fields)
_jr_line(cli a-adherence failed_fields.count "${_nf}")

_jr_studio(cli a-screen "${_A}" _o screen --references "${_refs}")
_jr_fields(cli a-screen "${_o}" ok result.outcome)

_jr_studio(cli a-reproduce "${_A}" _o reproduce)
_jr_fields(cli a-reproduce "${_o}" ok result.outcome result.plan_sha256 result.smf_sha256)
_jr_get(cli a-reproduce "${_o}" _cli_smf result smf_sha256)

_jr_studio(cli a-song-mgproj "${_A}" _o snapshot --out "${WORK}/A-song.mgproj")
_jr_fields(cli a-song-mgproj "${_o}" ok result.output.format result.output.sha256)

_jr_run(cli a-export-report 0 _o "${LEGACY}" export "${WORK}/A-song.mgproj" --dir "${WORK}/A-export" --name song --no-audio)
set(_report "${WORK}/A-export/song/export_report.json")
if(NOT EXISTS "${_report}")
    _jr_stop(cli a-export-report "export_report.json not written")
endif()
file(READ "${_report}" _rep)
string(JSON _items LENGTH "${_rep}" items)
_jr_line(cli a-export-report items "${_items}")
# MG-1269: drum tracks are percussion parts now, so no percussion_track item is counted.
_jr_fields(cli a-export-report "${_rep}" counts.velocities)

# Promotion on a second fresh workspace: a promotion needs an assistant-proposed draft, and main of A holds a plan.
set(_B "${WORK}/B")
_jr_run(cli b-create 0 _o "${WS}" create "${_B}" --title J2 --json)
_jr_run(cli b-compose 0 _o "${WS}" compose "${_B}" --seed 7 --rounds 0 --json)
_jr_fields(cli b-compose "${_o}" ok main_unchanged provider_calls proposal.branch proposal.hash)
_jr_get(cli b-compose "${_o}" _pc provider_calls)
_jr_expect(cli b-compose provider_calls "${_pc}" 0)
math(EXPR _provider_calls_seen "${_provider_calls_seen} + 1")
_jr_get(cli b-compose "${_o}" _cli_proposal_hash proposal hash)
_jr_get(cli b-compose "${_o}" _proposal_branch proposal branch)

_jr_studio(cli b-branches "${_B}" _o branch list)
_jr_fields(cli b-branches "${_o}" ok)
_jr_branch_head(cli b-branches "${_o}" _candidate result branches "${_proposal_branch}")

_jr_studio(cli b-info "${_B}" _o info)
_jr_fields(cli b-info "${_o}" ok result.head.content_hash)
_jr_get(cli b-info "${_o}" _b_main result head revision)

_jr_studio(cli b-promote-preview "${_B}" _o branch promote --candidate ${_candidate} --hash ${_cli_proposal_hash}
    --promote --branch main --base-revision ${_b_main} --dry-run)
_jr_fields(cli b-promote-preview "${_o}" ok dry_run result.result.envelope_hash result.result.score_hash)
string(JSON _nc LENGTH "${_o}" result conflicts)
_jr_line(cli b-promote-preview conflicts.count "${_nc}")
_jr_get(cli b-promote-preview "${_o}" _predicted result result envelope_hash)

# The apply names the main head read before the preview: it succeeds only if the preview left main unchanged.
_jr_studio(cli b-promote "${_B}" _o branch promote --candidate ${_candidate} --hash ${_cli_proposal_hash}
    --promote --branch main --base-revision ${_b_main})
_jr_fields(cli b-promote "${_o}" ok dry_run content_hash)

_jr_studio(cli b-info-after "${_B}" _o info)
_jr_fields(cli b-info-after "${_o}" ok result.head.content_hash)
_jr_get(cli b-info-after "${_o}" _after result head content_hash)
_jr_expect(cli b-info-after "main content hash after promotion vs the preview" "${_after}" "${_predicted}")

# ======================= MCP journey =======================
set(_C "${WORK}/C")
_jr_run(mcp m-create 0 _o "${WS}" create "${_C}" --title J3 --json)
file(READ "${_plan}" _plan_text)
_jr_json_string("${_plan_text}" _src)

_jr_mcp_phase(1 "${_C}" "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"tools/call\",\"params\":{\"name\":\"song.info\",\"arguments\":{}}}
{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"tools/call\",\"params\":{\"name\":\"mgl.lint\",\"arguments\":{\"source\":${_src}}}}
{\"jsonrpc\":\"2.0\",\"id\":4,\"method\":\"tools/call\",\"params\":{\"name\":\"plan.replay\",\"arguments\":{\"source\":${_src},\"seed\":${_seed}}}}
{\"jsonrpc\":\"2.0\",\"id\":5,\"method\":\"tools/call\",\"params\":{\"name\":\"song.compose_draft\",\"arguments\":{\"seed\":7,\"critique_rounds\":0}}}
" _r1)
_jr_mcp_result("${_r1}" m-info 2 _sc)
_jr_fields(mcp m-info "${_sc}" read_only)
_jr_mcp_result("${_r1}" m-lint 3 _sc)
_jr_fields(mcp m-lint "${_sc}" errors warnings)
_jr_mcp_result("${_r1}" m-replay 4 _sc)
_jr_fields(mcp m-replay "${_sc}" outcome plan_sha256 smf_sha256)
_jr_get(mcp m-replay "${_sc}" _mcp_plan plan_sha256)
_jr_get(mcp m-replay "${_sc}" _mcp_smf smf_sha256)
_jr_mcp_result("${_r1}" m-compose 5 _sc)
_jr_fields(mcp m-compose "${_sc}" provider_calls proposal_branch proposal_hash bars tracks notes)
_jr_get(mcp m-compose "${_sc}" _pc provider_calls)
_jr_expect(mcp m-compose provider_calls "${_pc}" 0)
math(EXPR _provider_calls_seen "${_provider_calls_seen} + 1")
_jr_get(mcp m-compose "${_sc}" _mcp_proposal_hash proposal_hash)
_jr_get(mcp m-compose "${_sc}" _mcp_branch proposal_branch)

_jr_mcp_phase(2 "${_C}" "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"tools/call\",\"params\":{\"name\":\"song.info\",\"arguments\":{}}}
" _r2)
_jr_mcp_result("${_r2}" m-branches 2 _sc)
_jr_fields(mcp m-branches "${_sc}" read_only)
_jr_branch_head(mcp m-branches "${_sc}" _m_candidate branches branches "${_mcp_branch}")
_jr_branch_head(mcp m-branches "${_sc}" _m_main branches branches main)

set(_promote_args "\"candidate_revision\":\"${_m_candidate}\",\"candidate_hash\":\"${_mcp_proposal_hash}\",\"into\":\"main\"")
# The apply names the reviewed target token, which only the preview reports: preview and apply are two server runs.
_jr_mcp_phase(3 "${_C}" "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"tools/call\",\"params\":{\"name\":\"song.promote\",\"arguments\":{${_promote_args},\"apply\":false}}}
" _r3)
_jr_mcp_result("${_r3}" m-promote-preview 2 _sc)
_jr_fields(mcp m-promote-preview "${_sc}" applied operation candidate.hash target.branch target.token)
string(JSON _nc LENGTH "${_sc}" conflicts)
_jr_line(mcp m-promote-preview conflicts.count "${_nc}")
_jr_get(mcp m-promote-preview "${_sc}" _m_token target token)

_jr_mcp_phase(4 "${_C}" "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"tools/call\",\"params\":{\"name\":\"song.promote\",\"arguments\":{${_promote_args},\"apply\":true,\"base_revision\":\"${_m_token}\"}}}
{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"tools/call\",\"params\":{\"name\":\"song.info\",\"arguments\":{}}}
" _r4)
_jr_mcp_result("${_r4}" m-promote 2 _sc)
file(WRITE "${WORK}/mcp-promote.json" "${_sc}")
_jr_fields(mcp m-promote "${_sc}" applied operation result.envelope_hash result.score_hash)
_jr_get(mcp m-promote "${_sc}" _mcp_promoted result envelope_hash)
_jr_mcp_result("${_r4}" m-info-after 3 _sc)
_jr_branch_head(mcp m-info-after "${_sc}" _m_main_after branches branches main)
if(_m_main_after STREQUAL _m_main)
    _jr_stop(mcp m-info-after "main head unchanged after the applied promotion")
endif()
_jr_line(mcp m-info-after main_head_changed true)

# ---- cross-path equalities ----
_jr_cross(replay-plan-sha256 "${_mcp_plan}" "${_plan_file_sha}")
_jr_cross(replay-smf-sha256 "${_mcp_smf}" "${_cli_smf}")
_jr_cross(composed-draft-hash "${_mcp_proposal_hash}" "${_cli_proposal_hash}")
_jr_cross(promoted-main-hash "${_mcp_promoted}" "${_after}")
get_property(_cross_ok GLOBAL PROPERTY JR_CROSS_OK)
get_property(_cross_fail GLOBAL PROPERTY JR_CROSS_FAIL)
list(LENGTH _cross_ok _n_cross)
if(_cross_fail)
    math(EXPR _errors "${_errors} + 1")
endif()

_jr_write_transcripts()

# ---- goldens ----
set(_steps "")
foreach(_j cli mcp)
    get_property(_lines GLOBAL PROPERTY JR_${_j}_LINES)
    set(_golden "${_golden_dir}/${_j}.txt")
    if(UPDATE_GOLDENS)
        string(REPLACE ";" "\n" _body "${_lines}")
        file(WRITE "${_golden}" "${_body}\n")
        message(STATUS "goldens updated: ${_j}.txt")
    endif()
    if(NOT EXISTS "${_golden}")
        message(STATUS "error: journey ${_j}: golden ${_j}.txt is missing (update with -DUPDATE_GOLDENS=ON after review)")
        math(EXPR _errors "${_errors} + 1")
        continue()
    endif()
    file(STRINGS "${_golden}" _glines)
    list(TRANSFORM _glines REPLACE "\r$" "")
    set(GOLDEN_${_j} "${_glines}")
    _jr_compare(${_j} "${_lines}" "${_glines}" _diffs)
    foreach(_d IN LISTS _diffs)
        message(STATUS "error: ${_d}")
        math(EXPR _errors "${_errors} + 1")
    endforeach()
    set(_step_names "")
    foreach(_l IN LISTS _lines)
        string(REGEX REPLACE " .*$" "" _s "${_l}")
        list(APPEND _step_names "${_s}")
    endforeach()
    list(REMOVE_DUPLICATES _step_names)
    list(LENGTH _step_names _ns)
    set(STEPS_${_j} ${_ns})
endforeach()

# ---- self-test: one planted changed golden value must be reported naming its step and field ----
set(_self 0)
# The planted copy is made from this run's own lines, so the self-test does not depend on the golden being current.
block(PROPAGATE _errors)
    get_property(_lines GLOBAL PROPERTY JR_cli_LINES)
    set(_planted "${_lines}")
    list(FIND _planted "a-reproduce result.outcome=reproduced" _at)
    if(_at GREATER_EQUAL 0)
        list(REMOVE_AT _planted ${_at})
        list(INSERT _planted ${_at} "a-reproduce result.outcome=differs")
        _jr_compare(cli "${_lines}" "${_planted}" _diffs)
        if(_diffs STREQUAL "journey cli step a-reproduce field result.outcome: got reproduced, golden differs")
            set(_self 1)
        endif()
    endif()
    if(NOT _self)
        message(STATUS "error: self-test: the planted golden change was not reported as expected (${_diffs})")
        math(EXPR _errors "${_errors} + 1")
    endif()
endblock()

if(_errors GREATER 0)
    message(FATAL_ERROR "r6_journeys: FAILED (${_errors})")
endif()
message(STATUS "r6_journeys: OK (cli ${STEPS_cli} steps, mcp ${STEPS_mcp} steps, cross-path ${_n_cross}/4, "
    "provider calls 0 in ${_provider_calls_seen}/2 reports, self-test 1/1 planted rejected)")
