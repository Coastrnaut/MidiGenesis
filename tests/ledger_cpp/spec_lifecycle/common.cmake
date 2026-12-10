# Shared helpers of the MG-1086 spec lifecycle drivers (governance.r8_spec_lifecycle_*). They reuse the MG-1003
# disposable-repository helpers (../spec_history/common.cmake: _sh_init, _sh_ledger, _sh_commit, _sh_git, _sh_state,
# _sh_check, _sh_has, _sh_lacks, _sh_json, _sh_finish) and add runners for `mg_ledger spec-lifecycle`.
# Owner rule (2026-12-09, steer.md 11.10 Q5/Q6): these drivers never delete, move or edit a real specs/ folder or record;
# every repository they change is created under SCRATCH (the build tree).
#   -DMG_LEDGER=<mg_ledger> -DSCRATCH=<dir> -DDRIVER=<name> (set by the driver)
include("${CMAKE_CURRENT_LIST_DIR}/../spec_history/common.cmake")

# _sl_exec(repo args...): mg_ledger --root repo spec-lifecycle args...; sets rc and out (no state check)
macro(_sl_exec repo)
    execute_process(COMMAND "${MG_LEDGER}" --root "${repo}" spec-lifecycle ${ARGN}
        RESULT_VARIABLE rc OUTPUT_VARIABLE _sl_o ERROR_VARIABLE _sl_e TIMEOUT 300)
    string(REPLACE "\r\n" "\n" out "${_sl_o}${_sl_e}")
endmacro()
# _sl_run(repo args...): as _sl_exec, and checks that refs, HEAD, index, status and objects are unchanged
macro(_sl_run repo)
    _sh_state("${repo}" _sl_before)
    _sl_exec("${repo}" ${ARGN})
    _sh_state("${repo}" _sl_after)
    set(_sl_same OFF)
    if(_sl_before STREQUAL _sl_after)
        set(_sl_same ON)
    endif()
    _sh_check("repository unchanged (spec-lifecycle ${ARGV1})" _sl_same)
endmacro()
# _sl_folder(out folder): the file/content argument list of a full Spec Kit folder
function(_sl_folder out folder)
    set(${out}
        "${folder}/spec.md" "# spec\n"
        "${folder}/plan.md" "# plan\n"
        "${folder}/tasks.md" "- [X] T001\n"
        "${folder}/checklists/requirements.md" "- [x] CHK001\n"
        "${folder}/amendments/001.md" "amendment\n"
        PARENT_SCOPE)
endfunction()
# _sl_auth(file plan_file features amendment): writes an authorization record naming the plan's SHA-256
function(_sl_auth file plan_file features)
    file(SHA256 "${plan_file}" _digest)
    set(_f "")
    foreach(_x IN LISTS features)
        if(_f STREQUAL "")
            set(_f "\"${_x}\"")
        else()
            set(_f "${_f}, \"${_x}\"")
        endif()
    endforeach()
    get_filename_component(_d "${file}" DIRECTORY)
    file(MAKE_DIRECTORY "${_d}")
    file(WRITE "${file}" "{\n  \"schema\": \"mg.r8.spec_retirement_authorization/1\",\n  \"amendment\": \"fixture amendment (disposable repository)\",\n  \"wave\": \"fixture-wave-1\",\n  \"approved_by\": \"fixture owner\",\n  \"x06_closeout\": \"fixture X06 record\",\n  \"plan_sha256\": \"${_digest}\",\n  \"features\": [${_f}]\n}\n")
endfunction()
