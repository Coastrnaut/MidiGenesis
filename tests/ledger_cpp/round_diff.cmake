# Harness for the Round 6 bootstrap and amendment commands of mg_ledger (MG-840, R6-264; CTest
# governance.round6_bootstrap): `mg_ledger round ...` and `mg_ledger amend-round6` run on scratch copies of the
# proposal, id map, round6-plan.md, autocreator.md and ledger, and each case checks the exit codes and a key line of
# stdout. Until MG-870 it also ran scripts/round6_bootstrap.py and the ledger tool on separate copies and compared
# stdout and every written file byte for byte (last all-equal run: the MG-870 parity record in
# specs/870-mg-870-retire-ledger-py-and-feature-evidence-py/parity.md); MG-870 retired that side with the ledger tool
# (round6_bootstrap.py runs it), and MG-873 retires round6_bootstrap.py. The inputs are the repository files and
# historical versions read with `git show` (the id map and plans before the cpptools and before the rp178 amendment,
# the proposal before the cpptools R6 ids, the ledger before Round 6 and before the cpptools amendment, the latter with
# its plan-derived identity fields following the current ledger, see _mg_identity_follows_current). Covers what the
# former tests/scripts/test_round6_bootstrap.py checked: mg_order mapping and batches, R6-order refusal, bad mg_order
# and counts, plan grammar refusals, plan-section, dry-run (validates, repository untouched), amendment mode (frozen
# ids kept, amended ids fixed, deferred predecessors, later-predecessor and gap refusals, second-apply refusal, apply
# on pre-amendment copies). cmake -P; CMake only (portable rule, owner 2026-12-04).
# Re-render robustness (chore/plan-render-robust-checks, 2026-12-05): no case compares a committed plan or ledger with
# a fresh render; each case checks exit codes and key lines. The historical inputs follow the current ledger's
# source_revision and plan-derived identity (a fixture record missing from the current ledger is fatal), and
# amend_apply_rerendered_pre_cpptools shows a whitespace-only re-render of the plans amends like the original.
#
#   -DMG_LEDGER=<exe> -DREPO=<repo> -DSCRATCH=<dir> [-DREPORT=<markdown file>]
cmake_minimum_required(VERSION 3.28)
foreach(_v MG_LEDGER REPO SCRATCH)
    if(NOT DEFINED ${_v} OR "${${_v}}" STREQUAL "")
        message(FATAL_ERROR "round_diff.cmake: -D${_v}= is required")
    endif()
endforeach()
set(FIXED_NOW "2026-12-04T12:00:00+00:00")
file(REMOVE_RECURSE "${SCRATCH}")
set(IN "${SCRATCH}/inputs")
file(MAKE_DIRECTORY "${IN}")

# ------------------------------------------------------------------------------------------------------------ inputs
function(_mg_git out_var)
    execute_process(COMMAND git -C "${REPO}" ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err
        OUTPUT_STRIP_TRAILING_WHITESPACE TIMEOUT 120)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "round_diff.cmake: git ${ARGN} failed (${rc}): ${err}")
    endif()
    set(${out_var} "${out}" PARENT_SCOPE)
endfunction()

function(_mg_show rev path dest)
    execute_process(COMMAND git -C "${REPO}" show "${rev}:${path}" OUTPUT_FILE "${dest}" RESULT_VARIABLE rc
        ERROR_VARIABLE err TIMEOUT 120)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "round_diff.cmake: git show ${rev}:${path} failed (${rc}): ${err} (full history needed)")
    endif()
endfunction()

# the parent of the oldest commit whose change to `path` adds or removes `text` (git log -S)
function(_mg_before text path out_var)
    _mg_git(revs log --format=%H "-S${text}" -- "${path}")
    if(revs STREQUAL "")
        message(FATAL_ERROR "round_diff.cmake: no commit changes ${text} in ${path} (full history needed)")
    endif()
    string(REPLACE "\n" ";" revs "${revs}")
    list(GET revs -1 oldest)
    _mg_git(parent rev-parse "${oldest}^")
    set(${out_var} "${parent}" PARENT_SCOPE)
endfunction()

# the platform newline form (the retired Python tool wrote the ledger with it; mg_ledger keeps the input's form)
function(_mg_native src dest)
    file(READ "${src}" t)
    string(REPLACE "\r\n" "\n" t "${t}")
    if(CMAKE_HOST_WIN32)
        string(REPLACE "\n" "\r\n" t "${t}")
    endif()
    file(WRITE "${dest}" "${t}")
endfunction()

set(_idmap_rel "docs/lab/engineering/rounds/round6/id-map.json")
set(_r6plan_rel "docs/lab/engineering/rounds/round6/round6-plan.md")
set(_act_rel "docs/lab/engineering/autocreator.md")
set(_prop_rel "docs/lab/round6/ledger-proposal.json")

file(COPY_FILE "${REPO}/${_prop_rel}" "${IN}/proposal-real.json")
file(COPY_FILE "${REPO}/docs/lab/round6/experiments-r6.md" "${IN}/experiments-r6.md")
file(COPY_FILE "${REPO}/${_idmap_rel}" "${IN}/id-map-current.json")
file(COPY_FILE "${REPO}/${_r6plan_rel}" "${IN}/round6-plan-current.md")
file(COPY_FILE "${REPO}/${_act_rel}" "${IN}/autocreator-current.md")
# Round 8 allocation 2026-12-09: once the ledger declares round8, the Round 6 amendments are frozen, so the "current"
# Round 6 ledger of these cases is the last one before the Round 8 append (round8.baseline_revision); the real ledger
# is kept as ledger-round8.json for the frozen-amendment case.
file(READ "${REPO}/.autonomy/ledger.json" _cur_ledger)
string(JSON _r8_base ERROR_VARIABLE _r8_err GET "${_cur_ledger}" round8 baseline_revision)
if(_r8_err)
    _mg_native("${REPO}/.autonomy/ledger.json" "${IN}/ledger-current.json")
else()
    _mg_native("${REPO}/.autonomy/ledger.json" "${IN}/ledger-round8.json")
    _mg_show("${_r8_base}" ".autonomy/ledger.json" "${IN}/ledger-pre-round8.json")
    _mg_native("${IN}/ledger-pre-round8.json" "${IN}/ledger-current.json")
endif()
unset(_cur_ledger)

_mg_before("\"name\": \"cpptools\"" "${_idmap_rel}" REV_PRE_CPPTOOLS)
_mg_before("\"amendments\"" "${_idmap_rel}" REV_PRE_RP178)
_mg_before("\"R6-260\"" "${_prop_rel}" REV_PROP_PRE_CPPTOOLS)
_mg_before("\"round6\": {" ".autonomy/ledger.json" REV_LEDGER_PRE_R6)
_mg_before("\"name\": \"cpptools\"" ".autonomy/ledger.json" REV_LEDGER_PRE_CPPTOOLS)
message(STATUS "round_diff.cmake: id map/plans before cpptools ${REV_PRE_CPPTOOLS}, before rp178 ${REV_PRE_RP178}; "
    "proposal before cpptools ${REV_PROP_PRE_CPPTOOLS}; ledger before Round 6 ${REV_LEDGER_PRE_R6}, before cpptools "
    "${REV_LEDGER_PRE_CPPTOOLS}")
foreach(_pair "pre-cpptools=${REV_PRE_CPPTOOLS}" "pre-rp178=${REV_PRE_RP178}")
    string(REPLACE "=" ";" _pair "${_pair}")
    list(GET _pair 0 _tag)
    list(GET _pair 1 _rev)
    _mg_show("${_rev}" "${_idmap_rel}" "${IN}/id-map-${_tag}.json")
    _mg_show("${_rev}" "${_r6plan_rel}" "${IN}/round6-plan-${_tag}.md")
    _mg_show("${_rev}" "${_act_rel}" "${IN}/autocreator-${_tag}.md")
endforeach()
_mg_show("${REV_PROP_PRE_CPPTOOLS}" "${_prop_rel}" "${IN}/proposal-pre-cpptools.json")
# a pure re-render of the pre-cpptools plans (whitespace-only lines, trailing blanks): amending them must work exactly
# like amending the originals (chore/plan-render-robust-checks)
foreach(_f round6-plan autocreator)
    file(READ "${IN}/${_f}-pre-cpptools.md" _t)
    string(REPLACE "\n\n" "\n  \n\n" _t "${_t}")
    string(REPLACE "(R6 ids resolve through the Round 6 id map).\n" "(R6 ids resolve through the Round 6 id map).   \n"
        _t "${_t}")
    file(WRITE "${IN}/${_f}-pre-cpptools-rerender.md" "${_t}")
endforeach()
_mg_show("${REV_LEDGER_PRE_R6}" ".autonomy/ledger.json" "${IN}/ledger-pre-r6-raw.lf")
_mg_show("${REV_LEDGER_PRE_CPPTOOLS}" ".autonomy/ledger.json" "${IN}/ledger-pre-cpptools-raw.lf")

# Every record's source_revision of `fixture` replaced by the current ledger's (where both are commit ids). The history
# rewrite of 2026-12-05 (owner-authorized force push, .autonomy/evidence removed from every commit) changed every
# commit id; a historical ledger blob keeps the old ids, which the validator refuses as "not an ancestor of HEAD". The
# current ledger's ids are ancestors of HEAD by its own validation. No commit id is named here; every other field stays
# historical.
function(_mg_revisions_follow_current fixture current dest)
    file(READ "${fixture}" f)
    file(READ "${current}" c)
    string(REPLACE "\r\n" "\n" f "${f}")
    string(REPLACE "\r\n" "\n" c "${c}")
    set(key "\n      \"source_revision\": \"")
    string(LENGTH "${key}" kl)
    set(out "")
    set(done 0)
    set(nc 0)
    set(n 1)
    while(TRUE)
        if(n LESS 1000)
            string(SUBSTRING "00${n}" 0 -1 num)
            string(LENGTH "${num}" len)
            math(EXPR cut "${len} - 3")
            string(SUBSTRING "${num}" ${cut} 3 num)
        else()
            set(num "${n}")
        endif()
        set(head "    {\n      \"id\": \"MG-${num}\",\n")
        string(FIND "${f}" "${head}" pf)
        if(pf EQUAL -1)
            break()
        endif()
        string(FIND "${c}" "${head}" pc)
        if(pc EQUAL -1)
            message(FATAL_ERROR "round_diff.cmake: MG-${num} of ${fixture} is not in the current ledger")
        endif()
        foreach(side f c)
            string(SUBSTRING "${${side}}" ${p${side}} 200000 win)
            string(FIND "${win}" "\n    }" end)
            string(SUBSTRING "${win}" 0 ${end} win)
            set(rev_${side} "")
            string(FIND "${win}" "${key}" k)
            if(NOT k EQUAL -1)
                math(EXPR k "${k} + ${kl}")
                string(SUBSTRING "${win}" ${k} 41 r)
                if(r MATCHES "^[0-9a-f]+\"$")
                    string(SUBSTRING "${r}" 0 40 rev_${side})
                    math(EXPR at_${side} "${p${side}} + ${k}")
                endif()
            endif()
        endforeach()
        if(NOT rev_f STREQUAL "" AND NOT rev_c STREQUAL "" AND NOT rev_f STREQUAL rev_c)
            math(EXPR keep "${at_f} - ${done}")
            string(SUBSTRING "${f}" ${done} ${keep} piece)
            string(APPEND out "${piece}${rev_c}")
            math(EXPR done "${at_f} + 40")
            math(EXPR nc "${nc} + 1")
        endif()
        math(EXPR n "${n} + 1")
    endwhile()
    if(n EQUAL 1)
        message(FATAL_ERROR "round_diff.cmake: no MG-001 record in ${fixture}")
    endif()
    string(SUBSTRING "${f}" ${done} -1 piece)
    string(APPEND out "${piece}")
    file(WRITE "${dest}" "${out}")
    get_filename_component(name "${fixture}" NAME)
    message(STATUS "round_diff.cmake: ${name}: source_revision of ${nc} record(s) follows the current ledger")
endfunction()
_mg_revisions_follow_current("${IN}/ledger-pre-r6-raw.lf" "${REPO}/.autonomy/ledger.json" "${IN}/ledger-pre-r6.lf")
_mg_native("${IN}/ledger-pre-r6.lf" "${IN}/ledger-pre-r6.json")
_mg_revisions_follow_current("${IN}/ledger-pre-cpptools-raw.lf" "${REPO}/.autonomy/ledger.json"
    "${IN}/ledger-pre-cpptools.lf")

# The plan-derived identity fields (name, phase, predecessors, slug, spec_path, scope, acceptance: the text from a
# record's "id" line to its "state" line) of every record of `fixture` replaced by the current ledger's, which the
# validator holds equal to the current plan. A plan re-render after the fixture's revision (RP-182, 2026-12-05:
# scripts/r6 -> scripts/experiments scope paths, MG-651/652 added as predecessors of MG-705/706/708/709/710/714/721)
# cascades into the ledger's identity fields; the historical ledger predates that cascade, so amending it against the
# current plan would make the validator refuse its predecessors. States, notes, evidence and every top-level block stay
# historical. Every fixture record must be in the current ledger.
function(_mg_identity_follows_current fixture current dest)
    file(READ "${fixture}" f)
    file(READ "${current}" c)
    string(REPLACE "\r\n" "\n" f "${f}")
    string(REPLACE "\r\n" "\n" c "${c}")
    set(out "")
    set(done 0)
    set(changed "")
    set(n 1)
    while(TRUE)
        if(n LESS 1000)
            string(SUBSTRING "00${n}" 0 -1 num)
            string(LENGTH "${num}" len)
            math(EXPR cut "${len} - 3")
            string(SUBSTRING "${num}" ${cut} 3 num)
        else()
            set(num "${n}")
        endif()
        set(head "    {\n      \"id\": \"MG-${num}\",\n")
        string(FIND "${f}" "${head}" pf)
        if(pf EQUAL -1)
            break()
        endif()
        string(FIND "${c}" "${head}" pc)
        if(pc EQUAL -1)
            message(FATAL_ERROR "round_diff.cmake: MG-${num} of ${fixture} is not in the current ledger")
        endif()
        foreach(side f c)
            string(SUBSTRING "${${side}}" ${p${side}} 200000 win)
            string(FIND "${win}" "\n      \"state\": " end)
            if(end EQUAL -1)
                message(FATAL_ERROR "round_diff.cmake: MG-${num} has no state line")
            endif()
            string(SUBSTRING "${win}" 0 ${end} block_${side})
        endforeach()
        if(NOT block_f STREQUAL block_c)
            math(EXPR keep "${pf} - ${done}")
            string(SUBSTRING "${f}" ${done} ${keep} piece)
            string(APPEND out "${piece}${block_c}")
            string(LENGTH "${block_f}" lf)
            math(EXPR done "${pf} + ${lf}")
            list(APPEND changed "MG-${num}")
        endif()
        math(EXPR n "${n} + 1")
    endwhile()
    if(n EQUAL 1)
        message(FATAL_ERROR "round_diff.cmake: no MG-001 record in ${fixture}")
    endif()
    string(SUBSTRING "${f}" ${done} -1 piece)
    string(APPEND out "${piece}")
    file(WRITE "${dest}" "${out}")
    list(LENGTH changed nc)
    list(JOIN changed " " changed)
    get_filename_component(name "${fixture}" NAME)
    message(STATUS "round_diff.cmake: ${name}: identity of ${nc} record(s) follows the current ledger: ${changed}")
endfunction()
_mg_identity_follows_current("${IN}/ledger-pre-cpptools.lf" "${REPO}/.autonomy/ledger.json"
    "${IN}/ledger-pre-cpptools-identity.lf")
_mg_native("${IN}/ledger-pre-cpptools-identity.lf" "${IN}/ledger-pre-cpptools.json")

# synthetic proposal of test_round6_bootstrap.py: R6-001 bootstrap; R6-003 feeds R6-002 (a later R6 number in an
# earlier batch), as in the real proposal
function(_mg_feature n preds phase out_var)
    set(id "R6-00${n}")
    set(${out_var} "{\"id\": \"${id}\", \"name\": \"Synthetic feature ${n}\", \"phase\": \"${phase}\", \"predecessors\": [${preds}], \"slug\": \"r6-00${n}-synthetic-feature-${n}\", \"spec_path\": \"specs/r6-00${n}-synthetic-feature-${n}\", \"scope\": \"Do synthetic thing ${n} (a, b; c)\", \"acceptance\": \"Thing ${n} is checked by a test\", \"state\": \"pending\", \"attempts\": 0, \"source_revision\": null, \"started_utc\": null, \"updated_utc\": null, \"checks\": [], \"evidence\": [], \"blocker\": null, \"divergence\": null, \"notes\": [], \"real_validation\": {\"state\": \"not_applicable\"}, \"next_action\": \"bind feature and execute actual SpecKit workflow\", \"speckit_prompts\": \"docs/lab/round6/prompts.md#r6-00${n}\", \"paper_claims\": [], \"theme\": \"T1\", \"experiments\": [], \"evidence_expected\": [], \"files\": [], \"kind\": \"build\", \"cost\": \"S\"}" PARENT_SCOPE)
endfunction()
function(_mg_synthetic dest mg_order f2_scope f3_scope)
    _mg_feature(1 "\"MG-643\"" "Round 6 bootstrap" f1)
    _mg_feature(2 "\"R6-001\", \"R6-003\"" "Round 6 test phase" f2)
    _mg_feature(3 "\"R6-001\"" "Round 6 test phase" f3)
    if(NOT f2_scope STREQUAL "")
        string(REPLACE "Do synthetic thing 2 (a, b; c)" "${f2_scope}" f2 "${f2}")
    endif()
    if(NOT f3_scope STREQUAL "")
        string(REPLACE "Do synthetic thing 3 (a, b; c)" "${f3_scope}" f3 "${f3}")
    endif()
    file(WRITE "${dest}" "{\"format\": \"midigenesis.round6.ledger_proposal\", \"historical_count\": 643, \"new_count\": 3, \"cumulative_count\": 646, \"batches\": [{\"index\": 1, \"features\": [\"R6-001\"]}, {\"index\": 2, \"features\": [\"R6-003\"]}, {\"index\": 3, \"features\": [\"R6-002\"]}], \"mg_order\": [${mg_order}], \"features\": [${f1}, ${f2}, ${f3}]}\n")
endfunction()
_mg_synthetic("${IN}/proposal-synthetic.json" "\"R6-001\", \"R6-003\", \"R6-002\"" "" "")
_mg_synthetic("${IN}/proposal-synthetic-r6order.json" "\"R6-001\", \"R6-002\", \"R6-003\"" "" "")
_mg_synthetic("${IN}/proposal-synthetic-badorder.json" "\"R6-001\", \"R6-003\", \"R6-099\"" "" "")
_mg_synthetic("${IN}/proposal-synthetic-grammar.json" "\"R6-001\", \"R6-003\", \"R6-002\"" "two\\nlines"
    "has **Acceptance:** inside")
file(READ "${IN}/proposal-synthetic.json" _t)
string(REPLACE "\"new_count\": 3" "\"new_count\": 4" _t "${_t}")
file(WRITE "${IN}/proposal-synthetic-count.json" "${_t}")
file(READ "${IN}/proposal-synthetic.json" _t)
string(REPLACE "\"predecessors\": [\"R6-001\"]" "\"predecessors\": [\"R6-777\", \"MG-700\"]" _t "${_t}")
file(WRITE "${IN}/proposal-synthetic-unknown.json" "${_t}")

# planted: R6-253 (MG-829) gains the later amended predecessor R6-254 (MG-830)
file(READ "${IN}/proposal-real.json" _t)
string(FIND "${_t}" "\"id\": \"R6-253\"" _p)
if(_p EQUAL -1)
    message(FATAL_ERROR "round_diff.cmake: R6-253 not in the proposal")
endif()
string(SUBSTRING "${_t}" 0 ${_p} _head)
string(SUBSTRING "${_t}" ${_p} -1 _tail)
string(FIND "${_tail}" "\"predecessors\": [" _q)
math(EXPR _q "${_q} + 17")
string(SUBSTRING "${_tail}" 0 ${_q} _a)
string(SUBSTRING "${_tail}" ${_q} -1 _b)
file(WRITE "${IN}/proposal-laterpred.json" "${_head}${_a}\"R6-254\", ${_b}")
# planted gap: the frozen entry MG-700 removed from the id map
file(READ "${IN}/id-map-current.json" _t)
string(JSON _n LENGTH "${_t}" features)
set(_k 0)
set(_gap -1)
while(_k LESS _n)
    string(JSON _m GET "${_t}" features ${_k} mg)
    if(_m STREQUAL "MG-700")
        set(_gap ${_k})
        break()
    endif()
    math(EXPR _k "${_k} + 1")
endwhile()
if(_gap EQUAL -1)
    message(FATAL_ERROR "round_diff.cmake: MG-700 not in the id map")
endif()
string(JSON _t REMOVE "${_t}" features ${_gap})
file(WRITE "${IN}/id-map-gap.json" "${_t}\n")

# ------------------------------------------------------------------------------------------------------------- cases
set(_rows "")
set(_failures "")
set(_ncases 0)

# _mg_case(NAME n TOOL bootstrap|ledger STEPS step... EXITS exit... [EXPECT text] [SETUP src=dst...] [ENV k=v...]
#          [NORMALIZE file...])
# A step is the command line after the tool name in the retired script's form (words joined with ^; mapped to
# `mg_ledger round bootstrap|amend ...` or, for TOOL ledger, `mg_ledger ...`); @SIDE@ is the side folder, @IN@ the
# input folder. NORMALIZE is kept for the case list (it named files compared with updated_utc normalized). SETUP copies inputs into each side folder first. EXPECT must appear in the last step's stdout.
function(_mg_case)
    cmake_parse_arguments(C "" "NAME;TOOL;EXPECT" "STEPS;EXITS;SETUP;ENV;NORMALIZE" ${ARGN})
    math(EXPR n "${_ncases} + 1")
    set(_ncases ${n} PARENT_SCOPE)
    set(sides cpp)
    set(problems "")
    foreach(side IN LISTS sides)
        set(dir "${SCRATCH}/${C_NAME}/${side}")
        file(MAKE_DIRECTORY "${dir}")
        foreach(s IN LISTS C_SETUP)
            string(REPLACE "=" ";" s "${s}")
            list(GET s 0 src)
            list(GET s 1 dst)
            get_filename_component(dd "${dir}/${dst}" DIRECTORY)
            file(MAKE_DIRECTORY "${dd}")
            file(COPY_FILE "${IN}/${src}" "${dir}/${dst}")
        endforeach()
        set(envs "MG_LEDGER_NOW=${FIXED_NOW}")
        foreach(e IN LISTS C_ENV)
            string(REPLACE "@SIDE@" "${dir}" e "${e}")
            list(APPEND envs "${e}")
        endforeach()
        file(TO_NATIVE_PATH "${dir}" dirn)
        set(k 0)
        set(${side}_rcs "")
        foreach(step IN LISTS C_STEPS)
            string(REPLACE "@SIDE@" "${dir}" step "${step}")
            string(REPLACE "@IN@" "${IN}" step "${step}")
            string(REPLACE "^" ";" args "${step}")
            list(GET args 0 w)
            list(REMOVE_AT args 0)
            if(C_TOOL STREQUAL "ledger")
                set(cmd "${MG_LEDGER}" --root "${REPO}" "${w}" ${args})
            elseif(w MATCHES "^amend-(.*)$")
                set(cmd "${MG_LEDGER}" --root "${REPO}" round amend "${CMAKE_MATCH_1}" ${args})
            else()
                set(cmd "${MG_LEDGER}" --root "${REPO}" round bootstrap "${w}" ${args})
            endif()
            execute_process(COMMAND "${CMAKE_COMMAND}" -E env ${envs} ${cmd} WORKING_DIRECTORY "${REPO}"
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 600)
            string(REPLACE "${dir}" "@SIDE@" out "${out}")
            string(REPLACE "${dirn}" "@SIDE@" out "${out}")
            set(${side}_out_${k} "${out}")
            set(${side}_err_${k} "${err}")
            list(APPEND ${side}_rcs "${rc}")
            list(GET C_EXITS ${k} want)
            if(NOT rc STREQUAL want)
                list(APPEND problems "${side} step ${k} exit ${rc}, expected ${want}")
                string(STRIP "${err}" err1)
                if(NOT err1 STREQUAL "")
                    string(SUBSTRING "${err1}" 0 600 err1)
                    list(APPEND problems "${side} stderr: ${err1}")
                endif()
            endif()
            set(last_${side} "${out}")
            math(EXPR k "${k} + 1")
        endforeach()
        if(NOT C_EXPECT STREQUAL "")
            string(FIND "${last_${side}}" "${C_EXPECT}" pos)
            if(pos EQUAL -1)
                list(APPEND problems "${side}: expected text not in the last stdout: ${C_EXPECT}")
            endif()
        endif()
    endforeach()
    list(JOIN C_EXITS "," want_txt)
    list(JOIN cpp_rcs "," cpp_txt)
    set(verdict CHECKED)
    if(problems)
        set(verdict DIFF)
        list(JOIN problems "; " p)
        message(STATUS "CASE ${C_NAME}: DIFF ${p}")
        set(_failures ${_failures} ${C_NAME} PARENT_SCOPE)
    else()
        message(STATUS "CASE ${C_NAME}: ${verdict} (exit ${cpp_txt})")
    endif()
    set(_rows "${_rows}| ${C_NAME} | ${want_txt} | ${cpp_txt} | ${verdict} |\n" PARENT_SCOPE)
endfunction()

set(P "--proposal^@SIDE@/proposal.json")
set(SYN "proposal-synthetic.json=proposal.json")
set(REAL "proposal-real.json=proposal.json")

# --- bootstrap: map, plan-section, dry-run
_mg_case(NAME map_synthetic TOOL bootstrap SETUP ${SYN} STEPS "map^${P}" EXITS 0 EXPECT "R6-003\tMG-645\tbatch 2")
_mg_case(NAME map_synthetic_r6_order_refused TOOL bootstrap SETUP ${SYN} STEPS "map^${P}^--order^r6" EXITS 1
    EXPECT "map refused (1 problem(s)) with order r6")
_mg_case(NAME map_real TOOL bootstrap SETUP ${REAL} STEPS "map^${P}" EXITS 0 EXPECT "every predecessor earlier")
_mg_case(NAME map_real_r6_order_refused TOOL bootstrap SETUP ${REAL} STEPS "map^${P}^--order=r6" EXITS 1
    EXPECT "with order r6")
_mg_case(NAME map_bad_mg_order_refused TOOL bootstrap SETUP "proposal-synthetic-badorder.json=proposal.json"
    STEPS "map^${P}" EXITS 1 EXPECT "mg_order must list every feature id exactly once")
_mg_case(NAME map_counts_unknown_refused TOOL bootstrap
    SETUP "proposal-synthetic-count.json=proposal.json" "proposal-synthetic-unknown.json=unknown.json"
    STEPS "map^${P}" "map^--proposal^@SIDE@/unknown.json" EXITS 1 1 EXPECT "predecessor MG-700 unknown")
_mg_case(NAME map_id_map_out_synthetic TOOL bootstrap SETUP ${SYN}
    STEPS "map^${P}^--id-map-out^@SIDE@/id-map-out.json" EXITS 0 EXPECT "mapped 3 features MG-644..MG-646")
_mg_case(NAME map_id_map_out_real_beside TOOL bootstrap SETUP ${REAL} "experiments-r6.md=experiments-r6.md"
    STEPS "map^${P}^--id-map-out^@SIDE@/id-map-out.json" EXITS 0 EXPECT "every predecessor earlier")
_mg_case(NAME plan_section_synthetic TOOL bootstrap SETUP ${SYN}
    STEPS "plan-section^${P}^--out^@SIDE@/out/round6-plan.md" EXITS 0 EXPECT "(3 entries)")
_mg_case(NAME plan_section_real TOOL bootstrap SETUP ${REAL} STEPS "plan-section^${P}^--out^@SIDE@/plan-section.md"
    EXITS 0 EXPECT "entries)")
_mg_case(NAME plan_section_grammar_refused TOOL bootstrap SETUP "proposal-synthetic-grammar.json=proposal.json"
    STEPS "plan-section^${P}^--out^@SIDE@/never.md" EXITS 1 EXPECT "scope contains a field marker")
_mg_case(NAME dry_run_synthetic_pre_round6 TOOL bootstrap SETUP ${SYN} "ledger-pre-r6.json=ledger.json"
    STEPS "dry-run^${P}^--ledger^@SIDE@/ledger.json^--workdir^@SIDE@/wd" EXITS 0 EXPECT "validate: ledger valid")
_mg_case(NAME dry_run_r6_order_refused TOOL bootstrap SETUP "proposal-synthetic-r6order.json=proposal.json"
    "ledger-pre-r6.json=ledger.json" STEPS "dry-run^${P}^--ledger^@SIDE@/ledger.json^--workdir^@SIDE@/wd" EXITS 1
    EXPECT "not earlier")
_mg_case(NAME dry_run_real_ledger TOOL bootstrap SETUP ${REAL} "ledger-current.json=ledger.json"
    STEPS "dry-run^${P}^--ledger^@SIDE@/ledger.json^--workdir^@SIDE@/wd" EXITS 1 EXPECT "dry run FAILED")

# --- amendment mode
set(PI "--proposal^@SIDE@/proposal.json^--id-map^@SIDE@/id-map.json")
set(APPLY "amend-apply^${PI}^--round6-plan^@SIDE@/round6-plan.md^--plan^@SIDE@/autocreator.md")
set(CUR ${REAL} "id-map-current.json=id-map.json" "round6-plan-current.md=round6-plan.md"
    "autocreator-current.md=autocreator.md")
set(PRE_CPP ${REAL} "id-map-pre-cpptools.json=id-map.json" "round6-plan-pre-cpptools.md=round6-plan.md"
    "autocreator-pre-cpptools.md=autocreator.md")
set(PRE_CPP_RERENDER ${REAL} "id-map-pre-cpptools.json=id-map.json"
    "round6-plan-pre-cpptools-rerender.md=round6-plan.md" "autocreator-pre-cpptools-rerender.md=autocreator.md")
set(PRE_RP "id-map-pre-rp178.json=id-map.json" "round6-plan-pre-rp178.md=round6-plan.md"
    "autocreator-pre-rp178.md=autocreator.md")
_mg_case(NAME amend_map_real TOOL bootstrap SETUP ${CUR} STEPS "amend-map^${PI}" EXITS 0
    EXPECT "every amended predecessor is an existing or earlier amended MG id")
_mg_case(NAME amend_section_real TOOL bootstrap SETUP ${CUR} STEPS "amend-section^${PI}^--out^@SIDE@/sec/amend.md"
    EXITS 0 EXPECT "entries)")
_mg_case(NAME amend_apply_current_refused TOOL bootstrap SETUP ${CUR} STEPS "${APPLY}" EXITS 1
    EXPECT "amendment rp178 already applied (MG-828 already in the id map)")
_mg_case(NAME amend_apply_pre_cpptools_then_second_refused TOOL bootstrap SETUP ${PRE_CPP} STEPS "${APPLY}" "${APPLY}"
    EXITS 0 1 EXPECT "amendment cpptools already applied")
_mg_case(NAME amend_apply_rerendered_pre_cpptools TOOL bootstrap SETUP ${PRE_CPP_RERENDER} STEPS "${APPLY}" "${APPLY}"
    EXITS 0 1 EXPECT "amendment cpptools already applied")
_mg_case(NAME amend_apply_pre_rp178_named TOOL bootstrap SETUP "proposal-pre-cpptools.json=proposal.json" ${PRE_RP}
    STEPS "${APPLY}^--amendment^rp178" "${APPLY}" EXITS 0 1 EXPECT "amendment cpptools has no R6 ids in the proposal yet")
_mg_case(NAME amend_apply_pre_rp178_pending_refused TOOL bootstrap SETUP ${REAL} ${PRE_RP} STEPS "${APPLY}" EXITS 1
    EXPECT "it belongs to amendment cpptools")
_mg_case(NAME amend_apply_out_of_order_refused TOOL bootstrap SETUP ${REAL} ${PRE_RP}
    STEPS "${APPLY}^--amendment^cpptools" EXITS 1 EXPECT "amendment rp178 is not applied; amendments apply in order")
_mg_case(NAME amend_apply_unknown_refused TOOL bootstrap SETUP ${PRE_CPP} STEPS "${APPLY}^--amendment=nope" EXITS 1
    EXPECT "amendment nope is not declared in round6_bootstrap.AMENDMENTS (rp178, cpptools")
_mg_case(NAME amend_map_later_predecessor_refused TOOL bootstrap SETUP "proposal-laterpred.json=proposal.json"
    "id-map-current.json=id-map.json" STEPS "amend-map^${PI}" EXITS 1
    EXPECT "R6-253 (MG-829): predecessor R6-254 (MG-830) is not an existing or earlier amended MG id")
_mg_case(NAME amend_map_gap_refused TOOL bootstrap SETUP ${REAL} "id-map-gap.json=id-map.json"
    STEPS "amend-map^${PI}" EXITS 1 EXPECT "frozen id map: MG ids are not MG-644..MG-827 once each (183 entries)")
_mg_case(NAME amend_dry_run_pre_cpptools TOOL bootstrap SETUP "ledger-pre-cpptools.json=ledger.json"
    "id-map-current.json=id-map.json"
    STEPS "amend-dry-run^--ledger^@SIDE@/ledger.json^--workdir^@SIDE@/wd^--id-map^@SIDE@/id-map.json" EXITS 0
    NORMALIZE "wd/ledger-amend-dryrun.json" EXPECT "amend dry run OK")
_mg_case(NAME amend_dry_run_current_refused TOOL bootstrap SETUP "ledger-current.json=ledger.json"
    STEPS "amend-dry-run^--ledger^@SIDE@/ledger.json^--workdir^@SIDE@/wd^--amendment^cpptools" EXITS 1
    EXPECT "Round 6 amendment cpptools already applied")

# --- mg_ledger amend-round6 (fixed clock, ledger copies in the platform newline form)
set(LENV "MG_LEDGER_PATH=@SIDE@/ledger.json")
_mg_case(NAME amend_round6_apply TOOL ledger SETUP "ledger-pre-cpptools.json=ledger.json" ENV ${LENV}
    STEPS "amend-round6" EXITS 0 EXPECT "amended round 6: ")
_mg_case(NAME amend_round6_dry_run TOOL ledger SETUP "ledger-pre-cpptools.json=ledger.json" ENV ${LENV}
    STEPS "amend-round6^--dry-run^--amendment^cpptools" EXITS 0 EXPECT "; validator: 0 errors; nothing written")
_mg_case(NAME amend_round6_already_refused TOOL ledger SETUP "ledger-pre-cpptools.json=ledger.json" ENV ${LENV}
    STEPS "amend-round6^--amendment^rp178" EXITS 1 EXPECT "Round 6 amendment rp178 already applied")
_mg_case(NAME amend_round6_unknown_refused TOOL ledger SETUP "ledger-current.json=ledger.json" ENV ${LENV}
    STEPS "amend-round6^--amendment^nope" EXITS 1 EXPECT "Round 6 amendment nope is not in the id map")
_mg_case(NAME amend_round6_current_refused TOOL ledger SETUP "ledger-current.json=ledger.json" ENV ${LENV}
    STEPS "amend-round6" EXITS 1 EXPECT "every amendment of the id map is in the ledger")
if(NOT _r8_err)
    _mg_case(NAME amend_round6_round8_frozen_refused TOOL ledger SETUP "ledger-round8.json=ledger.json" ENV ${LENV}
        STEPS "amend-round6" EXITS 1 EXPECT "round8 is declared; the Round 6 amendments are frozen")
endif()
_mg_case(NAME amend_round6_old_id_map TOOL ledger SETUP "ledger-pre-cpptools.json=ledger.json"
    "id-map-pre-cpptools.json=id-map.json" ENV ${LENV} STEPS "amend-round6^--id-map^@SIDE@/id-map.json" EXITS 1
    EXPECT "amend refused")
_mg_case(NAME amend_round6_write_manifest TOOL ledger SETUP "ledger-current.json=ledger.json" ENV ${LENV}
    STEPS "amend-round6^--write-manifest^--amendment^cpptools^--manifest^@SIDE@/m/ledger-amend-cpptools.json"
    EXITS 0 EXPECT "records)")
_mg_case(NAME amend_round6_check_manifest TOOL ledger SETUP "ledger-current.json=ledger.json" ENV ${LENV}
    STEPS "amend-round6^--check-manifest" EXITS 0 EXPECT "up to date")
_mg_case(NAME amend_round6_write_manifest_default_refused TOOL ledger SETUP "ledger-current.json=ledger.json"
    ENV ${LENV} STEPS "amend-round6^--write-manifest" EXITS 1 EXPECT "(name one with --amendment to rewrite its manifest)")

list(LENGTH _failures _nf)
if(DEFINED REPORT AND NOT REPORT STREQUAL "")
    file(WRITE "${REPORT}" "## round_diff.cmake: mg_ledger round and amend-round6 cases\n\n"
        "| Case | Expected exit(s) | mg_ledger exit(s) | Verdict |\n|---|---|---|---|\n${_rows}\n")
endif()
message(STATUS "round_diff.cmake: ${_ncases} case(s)\n| Case | Expected exit(s) | mg_ledger exit(s) | Verdict |\n${_rows}")
if(NOT _nf EQUAL 0)
    message(FATAL_ERROR "round_diff.cmake: ${_nf} case(s) differ: ${_failures}")
endif()
message(STATUS "round_diff.cmake: all cases CHECKED (mg_ledger exit codes and key lines)")
