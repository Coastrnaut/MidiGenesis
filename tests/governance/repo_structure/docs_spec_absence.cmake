# MG-1053 (reengineering backlog R8F44-AC05, shared execution with R8F02-AC04) CTest governance.r8_docs_spec_absence_fixture.
#   cmake -DREPO_CHECK=<mg_repo_check> -DGIT=<git> -DWORK=<dir> -P docs_spec_absence.cmake
# In a disposable git repository under WORK: commit a spec folder, remove it in a second commit, then
# (1) the cited commit still holds the spec (git cat-file -e <id>:<path>) and a made-up id does not;
# (2) `mg_repo_check docs-count --require-no-specs --citations` passes on the clean tree and fails while the spec is
# present; (3) the citation of an unreachable commit is refused (MG-1099). Never touches the checkout; starts no network connection.
cmake_minimum_required(VERSION 3.25)
foreach(v REPO_CHECK WORK)
    if(NOT ${v})
        message(FATAL_ERROR "r8_docs_spec_absence: ${v} is required")
    endif()
endforeach()
if(NOT GIT)
    message("SKIPPED: git not found")
    return()
endif()
set(repo "${WORK}/repo")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${repo}/specs/001-x" "${repo}/docs")
function(run_git)
    execute_process(COMMAND "${GIT}" -c user.name=fixture -c user.email=fixture@invalid -c commit.gpgsign=false
                            -c core.autocrlf=false ${ARGN}
                    WORKING_DIRECTORY "${repo}" RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "r8_docs_spec_absence: git ${ARGN} exited with ${rc}: ${out}${err}")
    endif()
    set(git_out "${out}" PARENT_SCOPE)
endfunction()
run_git(init -q)
file(WRITE "${repo}/specs/001-x/spec.md" "# Spec\n")
file(WRITE "${repo}/docs/guide.md" "# Guide\n")
run_git(add -A)
run_git(commit -q -m "spec present")
run_git(rev-parse HEAD)
string(STRIP "${git_out}" spec_commit)
file(WRITE "${WORK}/citations.tsv" "specs/001-x\t${spec_commit}\n")

execute_process(COMMAND "${REPO_CHECK}" docs-count --root "${repo}" --require-no-specs
                        --citations "${WORK}/citations.tsv"
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT rc EQUAL 1 OR NOT out MATCHES "active spec present")
    message(FATAL_ERROR "r8_docs_spec_absence: a present spec was not refused (exit ${rc}):\n${out}${err}")
endif()

file(REMOVE_RECURSE "${repo}/specs")
run_git(add -A)
run_git(commit -q -m "spec retired")
execute_process(COMMAND "${GIT}" cat-file -e "${spec_commit}:specs/001-x/spec.md" WORKING_DIRECTORY "${repo}"
                RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "r8_docs_spec_absence: the cited commit does not hold the retired spec")
endif()
execute_process(COMMAND "${GIT}" cat-file -e "0123456789abcdef0123456789abcdef01234567:specs/001-x/spec.md"
                WORKING_DIRECTORY "${repo}" RESULT_VARIABLE rc OUTPUT_QUIET ERROR_QUIET)
if(rc EQUAL 0)
    message(FATAL_ERROR "r8_docs_spec_absence: a made-up commit id resolved")
endif()
execute_process(COMMAND "${REPO_CHECK}" docs-count --root "${repo}" --require-no-specs
                        --citations "${WORK}/citations.tsv"
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "r8_docs_spec_absence: the clean tree with a reachable citation failed (exit ${rc}):\n${out}${err}")
endif()

# (3) MG-1099: with the commits reachable from HEAD in --commits, a citation of a reachable commit passes, and one of a
# made-up commit or of a commit that exists but that no branch holds fails.
run_git(rev-list HEAD)
file(WRITE "${WORK}/commits.txt" "${git_out}")
run_git(commit-tree -p "${spec_commit}" -m "on no branch" "${spec_commit}^{tree}")
string(STRIP "${git_out}" loose_commit)
run_git(cat-file -e "${loose_commit}:specs/001-x/spec.md")
execute_process(COMMAND "${REPO_CHECK}" docs-count --root "${repo}" --require-no-specs
                        --citations "${WORK}/citations.tsv" --commits "${WORK}/commits.txt"
                RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "r8_docs_spec_absence: a citation of a reachable commit failed (exit ${rc}):\n${out}${err}")
endif()
foreach(id "${loose_commit}" 0123456789abcdef0123456789abcdef01234567)
    file(WRITE "${WORK}/unreachable.tsv" "specs/001-x\t${id}\n")
    execute_process(COMMAND "${REPO_CHECK}" docs-count --root "${repo}" --require-no-specs
                            --citations "${WORK}/unreachable.tsv" --commits "${WORK}/commits.txt"
                    RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err)
    if(NOT rc EQUAL 1 OR NOT out MATCHES "citation specs/001-x names unknown commit ${id}")
        message(FATAL_ERROR "r8_docs_spec_absence: the unreachable commit ${id} was not refused (exit ${rc}):\n${out}${err}")
    endif()
endforeach()
message("r8_docs_spec_absence: OK commit=${spec_commit}")
