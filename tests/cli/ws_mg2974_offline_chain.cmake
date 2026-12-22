cmake_minimum_required(VERSION 3.25)  # script mode: string(JSON) and NEW policies on CMake 3.x too, as on CI
# MG-2974 (additions to MG-332): the real midigenesis_ws works end to end offline with --json on every verb:
# create, info, compose (offline, provider_calls 0), history, merge preview then --apply against the reviewed token,
# promote preview of the composed candidate, export --format mid twice (same bytes, export_report present), validate,
# and command (mg.workspace.command/1 workspace.info). main stays unchanged until the explicit merge apply.
# Planted misuses: an unknown option exits 2 and writes nothing; merge --apply with a stale token exits 7 and leaves
# main as it was.
#   cmake -DWS=<midigenesis_ws> -DWORK=<dir> -P ws_mg2974_offline_chain.cmake
foreach(v WS WORK)
    if(NOT DEFINED ${v} OR "${${v}}" STREQUAL "")
        message(FATAL_ERROR "mg2974: -D${v}=... is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(DIR "${WORK}/song")

# Runs one step; fails naming the step when the exit code differs from want_rc. Leaves OUT (stdout) and TEXT.
function(step name want_rc)
    execute_process(COMMAND "${WS}" ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 600)
    if(NOT "${rc}" STREQUAL "${want_rc}")
        string(SUBSTRING "${out}${err}" 0 400 head)
        message(FATAL_ERROR "mg2974 step '${name}': exit ${rc}, expected ${want_rc}:\n${head}")
    endif()
    set(OUT "${out}" PARENT_SCOPE)
    set(TEXT "${out}${err}" PARENT_SCOPE)
endfunction()

# Reads a JSON member (path given as separate keys/indexes) from OUT; fails naming the step when it is missing.
function(need var name)
    string(JSON value ERROR_VARIABLE e GET "${OUT}" ${ARGN})
    if(e)
        string(SUBSTRING "${OUT}" 0 400 head)
        message(FATAL_ERROR "mg2974 step '${name}': no JSON field '${ARGN}' (${e}):\n${head}")
    endif()
    set(${var} "${value}" PARENT_SCOPE)
endfunction()

function(need_equal name want)
    need(value "${name}" ${ARGN})
    if(NOT "${value}" STREQUAL "${want}")
        message(FATAL_ERROR "mg2974 step '${name}': field '${ARGN}' is '${value}', expected '${want}'")
    endif()
endfunction()

# The head revision of a branch, by name, from `info --json`.
function(branch_head var branch)
    step("info (${branch} head)" 0 info "${DIR}" --json)
    need(n "info" branches LENGTH)
    math(EXPR last "${n} - 1")
    foreach(i RANGE 0 ${last})
        need(bn "info" branches ${i} name)
        if(bn STREQUAL "${branch}")
            need(h "info" branches ${i} head)
            set(${var} "${h}" PARENT_SCOPE)
            return()
        endif()
    endforeach()
    message(FATAL_ERROR "mg2974: info lists no branch named '${branch}'")
endfunction()

set(steps 0)
# 1 create
step(create 0 create "${DIR}" --title "MG-2974 chain" --json)
need_equal(create ON ok)
need(_ create workspace)
math(EXPR steps "${steps} + 1")

# 2 info
step(info 0 info "${DIR}" --json)
need_equal(info ON ok)
need(_ info id)
need_equal(info "MG-2974 chain" title)
need(_ info branches)
math(EXPR steps "${steps} + 1")
branch_head(main0 main)

# 3 compose (offline)
step(compose 0 compose "${DIR}" --form "A:4,B:4" --seed 2974 --rounds 0 --json)
need_equal(compose ON ok)
need_equal(compose 0 provider_calls)
need_equal(compose ON main_unchanged)
need(proposal compose proposal branch)
need(proposal_hash compose proposal hash)
math(EXPR steps "${steps} + 1")
branch_head(main1 main)
if(NOT main1 STREQUAL main0)
    message(FATAL_ERROR "mg2974: compose moved main (${main0} -> ${main1})")
endif()

# 4 history (main and the proposal)
step(history 0 history "${DIR}" --json)
need_equal(history ON ok)
need(_ history revisions)
step("history proposal" 0 history "${DIR}" --branch "${proposal}" --json)
need_equal("history proposal" ON ok)
need(_ "history proposal" revisions 0)
math(EXPR steps "${steps} + 1")
branch_head(candidate "${proposal}")

# 5 merge preview
step("merge preview" 0 merge "${DIR}" --from "${proposal}" --into main --json)
need_equal("merge preview" ON ok)
need_equal("merge preview" "mg.ws.merge/1" schema)
need(token "merge preview" target token)
math(EXPR steps "${steps} + 1")
branch_head(main2 main)
if(NOT main2 STREQUAL main0)
    message(FATAL_ERROR "mg2974: the merge preview moved main (${main0} -> ${main2})")
endif()

# 6 merge apply against the reviewed token
step("merge apply" 0 merge "${DIR}" --from "${proposal}" --into main --base "${token}" --apply --json)
need_equal("merge apply" ON ok)
math(EXPR steps "${steps} + 1")
branch_head(main3 main)
if(main3 STREQUAL main0)
    message(FATAL_ERROR "mg2974: the merge apply left main at ${main0}")
endif()

# 7 promote preview of the composed candidate
step("promote preview" 0 promote "${DIR}" --candidate "${candidate}" --hash "${proposal_hash}" --into main --json)
need_equal("promote preview" ON ok)
math(EXPR steps "${steps} + 1")
branch_head(main4 main)
if(NOT main4 STREQUAL main3)
    message(FATAL_ERROR "mg2974: the promote preview moved main (${main3} -> ${main4})")
endif()

# 8, 9 export main twice
foreach(f a b)
    step("export ${f}" 0 export "${DIR}" --out "${WORK}/${f}.mid" --format mid --json)
    need_equal("export ${f}" ON ok)
    need(_ "export ${f}" bytes)
    need(_ "export ${f}" export_report)
    math(EXPR steps "${steps} + 1")
endforeach()
file(SHA256 "${WORK}/a.mid" sha_a)
file(SHA256 "${WORK}/b.mid" sha_b)
if(NOT sha_a STREQUAL sha_b)
    message(FATAL_ERROR "mg2974: two exports of the same revision differ (${sha_a} vs ${sha_b})")
endif()

# 10 validate
step(validate 0 validate "${DIR}" --json)
need_equal(validate ON ok)
need(_ validate problems)
math(EXPR steps "${steps} + 1")

# 11 command: one mg.workspace.command/1 read request
file(WRITE "${WORK}/info-request.json" "{\"schema\":\"mg.workspace.command/1\",\"command\":\"workspace.info\",\"params\":{}}\n")
step(command 0 command "${DIR}" --request "${WORK}/info-request.json")
string(JSON kind ERROR_VARIABLE e TYPE "${OUT}")
if(e OR NOT kind STREQUAL "OBJECT")
    string(SUBSTRING "${OUT}" 0 400 head)
    message(FATAL_ERROR "mg2974 step 'command': the answer is not one JSON object:\n${head}")
endif()
need_equal(command ON ok)
math(EXPR steps "${steps} + 1")

# Planted misuse 1: an unknown option is a usage error and writes nothing.
set(DIR2 "${WORK}/never")
step("planted unknown option" 2 create "${DIR2}" --title "never" --no-such-option)
if(EXISTS "${DIR2}")
    file(GLOB left "${DIR2}/*")
    if(left)
        message(FATAL_ERROR "mg2974: the refused create wrote into ${DIR2}: ${left}")
    endif()
endif()

# Planted misuse 2: applying with the token from before the first apply is refused and main stays.
step("planted stale token" 7 merge "${DIR}" --from "${proposal}" --into main --base "${token}" --apply --json)
branch_head(main5 main)
if(NOT main5 STREQUAL main3)
    message(FATAL_ERROR "mg2974: the refused stale apply moved main (${main3} -> ${main5})")
endif()

message(STATUS "mg2974 offline chain: OK ${steps} steps, 2 refusals")
