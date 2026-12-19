# MG-891 cli.r6_studio_analyze_engine_mode (cmake -P, offline). `--engine-mode`, `--humanize off` and `--groove 0` on
# `studio snapshot` and `studio analyze`, on ONE hand-built plan written by this script into its work directory
# (research condition 5: boundary-aware only on hand-built or planted fixtures; never the plan item 004 songs, the E17
# variants or MG-760/MG-766 output). Every input is logged.
#  US2-1 no option and --engine-mode default give the same snapshot file as `midigenesis mgl compile` (default);
#  US2-2 boundary-aware snapshot --out equals `midigenesis mgl compile --engine-mode boundary-aware` (same seed) and
#        differs from default; `realisation` names the mode, the seed, humanize off and groove 0;
#  US2-3 an unknown mode exits 2 (studio.usage.engine_mode) and a repeated one exits 2 (studio.usage.repeated_option, MG-1646) on both commands;
#  US2-4 a .mid input with --engine-mode, --humanize or --groove exits 2 with that option's code;
#  FR-009 --humanize on and --groove 1 exit 2 (studio.usage.humanize, studio.usage.groove);
#  analyze --all with the mode: realisation names it; the analysed notes (seams.scored_notes.notes_sha256) equal the
#        notes snapshot realised (realisation.notes_sha256 of the snapshot call).
# Inputs: -DLEGACY=<midigenesis> -DWS=<midigenesis_ws> -DWORK=<scratch dir>
cmake_minimum_required(VERSION 3.25)
set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(_plan "${WORK}/hand_built.mgl")
file(WRITE "${_plan}" "// MG-891 hand-built plan: two sections, a lead ENGINE track. Written by studio_engine_mode.cmake.
MGL 1
COMPOSITION \"MG-891 hand-built\"
KEY C_MAJOR
TEMPO 96
METER 4/4
SECTION VERSE 4 BARS { TYPE VERSE }
SECTION CHORUS 4 BARS { TYPE CHORUS }
HARMONY main { C | Am | F | G }
TRACK BASS { ENGINE bass_octave; ROLE BASS; REGISTER C2..C3 }
TRACK LEAD { ENGINE contour_arch; ROLE LEAD; REGISTER G4..G5 }
")
message(STATUS "input: ${_plan} (hand-built by this script; seed 3)")

function(ws out_rc out_text)
    execute_process(COMMAND "${WS}" studio ${ARGN} --json OUTPUT_VARIABLE _o ERROR_VARIABLE _e RESULT_VARIABLE _rc)
    set(${out_rc} "${_rc}" PARENT_SCOPE)
    set(${out_text} "${_o}" PARENT_SCOPE)
endfunction()
function(get out text)
    string(JSON _v ERROR_VARIABLE _e GET "${text}" ${ARGN})
    if(_e)
        set(_v "")
    endif()
    set(${out} "${_v}" PARENT_SCOPE)
endfunction()

# reference files from the legacy compiler
foreach(_m default boundary-aware)
    execute_process(COMMAND "${LEGACY}" mgl compile "${_plan}" --out "${WORK}/ref_${_m}.mid" --seed 3 --engine-mode ${_m}
        RESULT_VARIABLE _rc ERROR_VARIABLE _e)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "r6_studio_analyze_engine_mode: mgl compile --engine-mode ${_m} exit ${_rc}: ${_e}")
    endif()
    file(SHA256 "${WORK}/ref_${_m}.mid" _ref_${_m})
endforeach()
if(_ref_default STREQUAL _ref_boundary-aware)
    fail("the hand-built plan realises identically in both modes (the test would prove nothing)")
endif()

# US2-1 / US2-2: snapshot --out per mode
foreach(_case none default boundary-aware)
    if(_case STREQUAL "none")
        set(_opt "")
        set(_m default)
    else()
        set(_opt --engine-mode ${_case})
        set(_m ${_case})
    endif()
    ws(_rc _t snapshot --input "${_plan}" --seed 3 ${_opt} --humanize off --groove 0 --out "${WORK}/snap_${_case}.mid")
    if(NOT _rc EQUAL 0 OR NOT EXISTS "${WORK}/snap_${_case}.mid")
        fail("snapshot (${_case}) exit ${_rc}")
        continue()
    endif()
    file(SHA256 "${WORK}/snap_${_case}.mid" _s)
    if(NOT _s STREQUAL _ref_${_m})
        fail("snapshot (${_case}) differs from mgl compile --engine-mode ${_m}")
    endif()
    get(_mode "${_t}" result realisation engine_mode)
    get(_seed "${_t}" result realisation seed)
    get(_hum "${_t}" result realisation humanize)
    get(_gr "${_t}" result realisation groove)
    get(_snap_notes_${_case} "${_t}" result realisation notes_sha256)
    get(_ov "${_t}" result output overlap_rewrites)
    if(NOT _ov MATCHES "^[0-9]+$")
        fail("snapshot (${_case}) output.overlap_rewrites is not a count: '${_ov}'")
    endif()
    if(NOT _mode STREQUAL _m OR NOT _seed STREQUAL "3" OR NOT _hum STREQUAL "off" OR NOT _gr STREQUAL "0")
        fail("snapshot (${_case}) realisation: mode '${_mode}' seed '${_seed}' humanize '${_hum}' groove '${_gr}'")
    else()
        message(STATUS "snapshot ${_case}: equals mgl compile --engine-mode ${_m}; realisation ok")
    endif()
endforeach()

# analyze --all with the mode: realisation, and the analysed notes are the snapshot's notes
ws(_rc _t analyze --all --input "${_plan}" --seed 3 --engine-mode boundary-aware --humanize off --groove 0)
get(_mode "${_t}" result realisation engine_mode)
get(_notes "${_t}" result seams scored_notes notes_sha256)
if(NOT _rc EQUAL 0 OR NOT _mode STREQUAL "boundary-aware" OR _notes STREQUAL "")
    fail("analyze --all boundary-aware exit ${_rc}, realisation mode '${_mode}', notes '${_notes}'")
endif()
if(NOT _snap_notes_boundary-aware STREQUAL _notes)
    fail("analyzed boundary-aware notes ${_notes} != the notes snapshot realised ${_snap_notes_boundary-aware}")
endif()
ws(_rc _t2 analyze --all --input "${WORK}/snap_boundary-aware.mid")
get(_r "${_t2}" result realisation)
if(NOT _r STREQUAL "")
    fail("a recorded (.mid) input reported an MGL realisation")
endif()
ws(_rc _t analyze --input "${_plan}" --seed 3 --engine-mode boundary-aware)
get(_r "${_t}" result realisation)
if(NOT _rc EQUAL 0 OR NOT _r STREQUAL "")
    fail("analyze without --all: exit ${_rc}, realisation '${_r}' (want none)")
endif()

# refusals (exit 2 and the code)
macro(refused code)
    ws(_rc _t ${ARGN})
    get(_c "${_t}" error code)
    if(NOT _rc EQUAL 2 OR NOT _c STREQUAL "${code}")
        fail("'${ARGN}': exit ${_rc}, code '${_c}' (want 2, ${code})")
    else()
        message(STATUS "refused as ${code}: ${ARGN}")
    endif()
endmacro()
refused(studio.usage.engine_mode snapshot --input "${_plan}" --engine-mode loud --out "${WORK}/bad.mid")
refused(studio.usage.engine_mode analyze --all --input "${_plan}" --engine-mode loud)
refused(studio.usage.engine_mode analyze --all --input "${WORK}/ref_default.mid" --engine-mode boundary-aware)
refused(studio.usage.humanize analyze --all --input "${WORK}/ref_default.mid" --humanize off)
refused(studio.usage.groove snapshot --input "${WORK}/ref_default.mid" --groove 0 --out "${WORK}/bad2.mid")
refused(studio.usage.humanize analyze --all --input "${_plan}" --humanize on)
refused(studio.usage.groove snapshot --input "${_plan}" --groove 1 --out "${WORK}/bad3.mid")
# MG-1646: a repeated option is refused by the one shared rule (studio.usage.repeated_option, still exit 2).
refused(studio.usage.repeated_option snapshot --input "${_plan}" --engine-mode default --engine-mode boundary-aware --out "${WORK}/bad4.mid")
refused(studio.usage.repeated_option analyze --all --input "${_plan}" --humanize off --humanize off)
ws(_rc _t snapshot --input "${_plan}" --engine-mode loud --out "${WORK}/bad.mid")
get(_msg "${_t}" error message)
if(NOT _msg MATCHES "default\\|boundary-aware")
    fail("the unknown-mode message does not list default|boundary-aware: ${_msg}")
endif()
foreach(_f bad bad2 bad3 bad4)
    if(EXISTS "${WORK}/${_f}.mid")
        fail("a refused call wrote ${_f}.mid")
    endif()
endforeach()

if(_failures GREATER 0)
    message(FATAL_ERROR "r6_studio_analyze_engine_mode: ${_failures} failure(s)")
endif()
message("r6_studio_analyze_engine_mode: OK")
