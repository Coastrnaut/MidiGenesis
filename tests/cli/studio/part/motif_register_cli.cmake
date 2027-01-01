cmake_minimum_required(VERSION 3.25)
# MG-4918 cli.studio_part_motif_register: `studio part alternatives --context` with `--motif`, `--register-low N` and
# `--register-high N` hands MG-1062's motif continuity and hard register to the library's region regeneration
# (core.context_section_routes 1b shows equal event hashes against the library). Here, through the real binary: the
# register changes the version and repeats; the options without --context, a range that is not one, a value that is
# not a number and a register that cannot hold the hook of the bar before are refused with the library's code, exit 5;
# a refusal on a project stores no proposal; without the options the rows have no new members and repeat.
# Inputs: -DCORE= (midigenesis_studio_core) -DWS= (midigenesis_ws) -DWORK=
set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
file(WRITE "${WORK}/song.mgl" "MGL 1
COMPOSITION \"Motif and register\"
KEY C_MAJOR
TEMPO 110
METER 4/4
SECTION A 4 BARS
SECTION B 4 BARS
SECTION C 4 BARS
HARMONY main { C | F | G | C | Am | F | G | C | C | F | G | C }
THEME HOOK { MOTIF C5 E5 G5 E5 D5 C5; RHYTHM 1/4 1/4 1/4 1/4 1/2 1/2 }
TRACK LEAD { ENGINE contour_arch; ROLE LEAD; FOLLOW HARMONY main; REGISTER C4..C6 }
TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; FOLLOW HARMONY main; REGISTER C2..C3 }
")
set(_song "${WORK}/song.mgl")
execute_process(COMMAND "${CORE}" studio snapshot --input "${_song}" --out "${WORK}/song.json" --json OUTPUT_VARIABLE _snap ERROR_VARIABLE _err
                RESULT_VARIABLE _rc TIMEOUT 120)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "snapshot exit ${_rc}: ${_err}")
endif()
file(READ "${WORK}/song.json" _songJson)
string(JSON _track ERROR_VARIABLE _e GET "${_songJson}" tracks 0 id)
string(JSON _trackName ERROR_VARIABLE _e2 GET "${_songJson}" tracks 0 name)
if(_e OR NOT _trackName STREQUAL "LEAD")
    message(FATAL_ERROR "no lead track id in the snapshot's song: ${_e} ${_trackName}")
endif()

# alternatives(out rc start end ARGS...): one version of bars [start, end) as a dry run on the song.
function(alternatives out_var rc_var start end)
    execute_process(COMMAND "${CORE}" studio part alternatives --track ${_track} --start-bar ${start} --end-bar ${end} --n 1 --input "${_song}" --dry-run --json ${ARGN}
                    OUTPUT_VARIABLE _o ERROR_VARIABLE _er RESULT_VARIABLE _r TIMEOUT 300)
    set(${out_var} "${_o}" PARENT_SCOPE)
    set(${rc_var} "${_r}" PARENT_SCOPE)
endfunction()
function(version_hash out_var json)
    string(JSON _h ERROR_VARIABLE _e GET "${json}" result versions 0 event_hash)
    if(_e)
        set(_h "")
    endif()
    set(${out_var} "${_h}" PARENT_SCOPE)
endfunction()

# 1. The register reaches the library: register 72..79 lies above the bars' old notes, so the version differs from
#    the context arm alone; the same request repeats.
alternatives(_arm _rc 8 12 --context)
version_hash(_harm "${_arm}")
alternatives(_reg _rc2 8 12 --context --register-low 72 --register-high 79)
version_hash(_hreg "${_reg}")
alternatives(_reg2 _rc3 8 12 --context --register-low 72 --register-high 79)
version_hash(_hreg2 "${_reg2}")
if(NOT _rc EQUAL 0 OR NOT _rc2 EQUAL 0 OR NOT _rc3 EQUAL 0 OR _harm STREQUAL "" OR _hreg STREQUAL "")
    fail("context or register request failed: ${_rc} ${_rc2} ${_rc3}: ${_reg}")
elseif(_hreg STREQUAL _harm)
    fail("the register did not reach the library (same notes as --context alone)")
elseif(NOT _hreg STREQUAL _hreg2)
    fail("the register request does not repeat")
endif()
# 2. The motif reaches the library: bars 1-3 follow bar 0, which holds the lead's opening notes.
alternatives(_arm1 _rc 1 4 --context)
version_hash(_harm1 "${_arm1}")
alternatives(_mot _rc2 1 4 --context --motif)
version_hash(_hmot "${_mot}")
if(NOT _rc EQUAL 0 OR NOT _rc2 EQUAL 0 OR _hmot STREQUAL "")
    fail("motif request failed: ${_rc} ${_rc2}: ${_mot}")
elseif(_hmot STREQUAL _harm1)
    fail("--motif did not reach the library (same notes as --context alone)")
endif()
# The hook of bar 7 spans two octaves (placed: pitches 41-65), so 72..79 holds it in no octave (spec scenario 5, refused
# below); a register two octaves wide holds it (48..84, one octave up).
alternatives(_both _rc 8 12 --context --motif --register-low 48 --register-high 84)
if(NOT _rc EQUAL 0)
    fail("--motif with a register exited ${_rc}: ${_both}")
endif()
# 3. Without the options: the rows are as before and repeat.
# Each --input call stores the song afresh, so its revision ids are new each time; the rows are compared without them.
function(without_revisions out_var json)
    string(JSON _j ERROR_VARIABLE _e REMOVE "${json}" revision)
    string(JSON _j ERROR_VARIABLE _e REMOVE "${_j}" result base_revision)
    string(JSON _j ERROR_VARIABLE _e REMOVE "${_j}" result versions 0 id)
    set(${out_var} "${_j}" PARENT_SCOPE)
endfunction()
alternatives(_plain _rc 8 12)
alternatives(_plain2 _rc2 8 12)
without_revisions(_plainRows "${_plain}")
without_revisions(_plainRows2 "${_plain2}")
if(NOT _rc EQUAL 0 OR _plainRows STREQUAL "" OR NOT _plainRows STREQUAL _plainRows2)
    fail("plain alternatives exited ${_rc} or does not repeat")
endif()
foreach(_member motif register_low register_high)
    string(JSON _x ERROR_VARIABLE _e GET "${_plain}" result versions 0 ${_member})
    if(NOT _e)
        fail("a plain version carries ${_member}")
    endif()
endforeach()

# 4. Refusals keep the library's code, exit 5 (case: code|start|end|args...).
foreach(_case "regen.context_required|8|12|--motif" "regen.context_required|8|12|--register-low|72|--register-high|79"
              "regen.bad_register|8|12|--context|--register-low|79|--register-high|72" "regen.bad_register|8|12|--context|--register-low|72"
              "regen.bad_register|8|12|--context|--register-low|72|--register-high|128"
              "studio.validation.part|8|12|--context|--register-low|C4|--register-high|79"
              "regen.context_conflict|1|4|--context|--motif|--register-low|60|--register-high|60"
              "regen.context_conflict|8|12|--context|--motif|--register-low|72|--register-high|79")
    string(REPLACE "|" ";" _parts "${_case}")
    list(POP_FRONT _parts _code _start _end)
    alternatives(_err_out _rc ${_start} ${_end} ${_parts})
    if(NOT _rc EQUAL 5)
        fail("${_parts}: exit ${_rc}, expected 5: ${_err_out}")
    endif()
    string(FIND "${_err_out}" "\"${_code}\"" _at)
    string(FIND "${_err_out}" "nothing was written" _nw)
    if(_at LESS 0 OR _nw LESS 0)
        fail("${_parts}: code ${_code} or 'nothing was written' not shown: ${_err_out}")
    endif()
endforeach()

# 5. On a project: a refused request stores no proposal; an accepted one stores one (the count is read the same way).
set(P "${WORK}/project")
execute_process(COMMAND "${WS}" import "${_song}" --into "${P}" --json RESULT_VARIABLE _rc OUTPUT_VARIABLE _o ERROR_VARIABLE _er TIMEOUT 120)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "import exit ${_rc}: ${_er}")
endif()
function(project_state head_var count_var)
    execute_process(COMMAND "${WS}" studio info --project "${P}" --json OUTPUT_VARIABLE _i RESULT_VARIABLE _r TIMEOUT 120)
    string(JSON _h ERROR_VARIABLE _e GET "${_i}" result head revision)
    execute_process(COMMAND "${WS}" studio proposals list --project "${P}" --json OUTPUT_VARIABLE _l RESULT_VARIABLE _r2 TIMEOUT 120)
    string(JSON _c ERROR_VARIABLE _e2 GET "${_l}" result count)
    if(_e OR _e2)
        message(FATAL_ERROR "studio info or proposals list unreadable: ${_i} ${_l}")
    endif()
    set(${head_var} "${_h}" PARENT_SCOPE)
    set(${count_var} "${_c}" PARENT_SCOPE)
endfunction()
project_state(_head _count0)
execute_process(COMMAND "${WS}" studio part alternatives --project "${P}" --base-revision ${_head} --track ${_track} --start-bar 8 --end-bar 12 --n 1
                        --context --register-low 79 --register-high 72 --json OUTPUT_VARIABLE _o RESULT_VARIABLE _rc TIMEOUT 300)
project_state(_head1 _count1)
if(NOT _rc EQUAL 5 OR NOT _count1 EQUAL _count0 OR NOT _head1 STREQUAL _head)
    fail("a refused request on the project: exit ${_rc}, proposals ${_count0} -> ${_count1}, head ${_head} -> ${_head1}: ${_o}")
endif()
execute_process(COMMAND "${WS}" studio part alternatives --project "${P}" --base-revision ${_head} --track ${_track} --start-bar 8 --end-bar 12 --n 1
                        --context --register-low 72 --register-high 79 --json OUTPUT_VARIABLE _o RESULT_VARIABLE _rc TIMEOUT 300)
project_state(_head2 _count2)
math(EXPR _want "${_count0} + 1")
if(NOT _rc EQUAL 0 OR NOT _count2 EQUAL _want)
    fail("an accepted request on the project: exit ${_rc}, proposals ${_count0} -> ${_count2}: ${_o}")
endif()

if(_failures GREATER 0)
    message(FATAL_ERROR "cli.studio_part_motif_register: ${_failures} failure(s)")
endif()
message(STATUS "cli.studio_part_motif_register: OK")
