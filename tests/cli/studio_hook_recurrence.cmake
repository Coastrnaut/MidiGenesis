cmake_minimum_required(VERSION 3.25)
# MG-3831 cli.studio_hook_recurrence: `studio melody recurrence` finds the theme of a written song on its notes, `studio
# edit hook` marks bars as the hook (dry run on a copy) and wrong
# requests are refused with their code. Judged by the exit code. Inputs: -DCORE= (midigenesis_studio_core)
# -DWORK=
set(_failures 0)
macro(fail msg)
    message(STATUS "FAIL: ${msg}")
    math(EXPR _failures "${_failures} + 1")
endmacro()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
file(WRITE "${WORK}/song.mgl" "MGL 1
COMPOSITION \"Hook\"
KEY C_MAJOR
TEMPO 110
SECTION A 4 BARS
HARMONY main { C | F | G | C }
THEME HOOK { MOTIF C4 E4 G4 E4; RHYTHM 1/4 1/4 1/4 1/4 }
TRACK LEAD { ROLE LEAD; THEME HOOK }
TRACK BASS { ENGINE bass_root_fifth; ROLE BASS; REGISTER C2..C3 }
")
# studio(<want exit> <out variable> args...)
function(studio want out)
    execute_process(COMMAND "${CORE}" studio ${ARGN} --json OUTPUT_VARIABLE _o ERROR_VARIABLE _e RESULT_VARIABLE _rc TIMEOUT 120)
    if(NOT _rc EQUAL want)
        message(STATUS "FAIL: studio ${ARGN}: exit ${_rc}, want ${want}: ${_o}${_e}")
        math(EXPR _n "${_failures} + 1")
        set(_failures ${_n} PARENT_SCOPE)
    endif()
    set(${out} "${_o}" PARENT_SCOPE)
endfunction()
function(want json value)
    string(JSON _v ERROR_VARIABLE _e GET "${json}" result ${ARGN})
    if(NOT "${_v}" STREQUAL "${value}")
        message(STATUS "FAIL: ${ARGN} is '${_v}' (${_e}), want '${value}'")
        math(EXPR _n "${_failures} + 1")
        set(_failures ${_n} PARENT_SCOPE)
    endif()
endfunction()

studio(0 _r melody recurrence --input "${WORK}/song.mgl")
want("${_r}" "mg.hook_recurrence/1" schema)
want("${_r}" "theme_named_hook" declared_hook source)
want("${_r}" "1" themes 0 sections_with_theme)
string(JSON _places ERROR_VARIABLE _e LENGTH "${_r}" result themes 0 places)
if(NOT _places GREATER 0)
    fail("the theme has no place: ${_e}")
endif()

# MG-3047: the recall labels on request; a value that is not a boolean is refused; without it no label is shown.
if(_r MATCHES "\"recall")
    fail("the default report shows recall labels")
endif()
# MG-3047 SC-003: the default report byte for byte. The hash is that of the same call on the build before MG-3047
# (c3c9a59fe9), line ends as LF, without the envelope's content_hash and revision lines (the revision is new in every run).
string(REPLACE "\r" "" _default "${_r}")
string(REGEX REPLACE "\n \"(content_hash|revision)\": [^\n]*" "" _default "${_default}")
string(SHA256 _got "${_default}")
if(NOT _got STREQUAL "4e5a2aa219dbf545405669d91c5de9599e831e2a67089843e9a1809f3b9a29c9")
    fail("the default report differs from the build before MG-3047: ${_got}: ${_default}")
endif()
studio(0 _r melody recurrence --input "${WORK}/song.mgl" --params "{\"recall\": true}")
want("${_r}" "exact" themes 0 places 0 recall)
want("${_r}" "ON" themes 0 places 0 reference)
string(JSON _exact ERROR_VARIABLE _e GET "${_r}" result themes 0 recall_counts exact)
string(JSON _changed ERROR_VARIABLE _e2 GET "${_r}" result themes 0 recall_counts transformed)
math(EXPR _sum "${_exact} + ${_changed}")
if(_e OR _e2 OR NOT _sum EQUAL _places)
    fail("recall_counts ${_exact} + ${_changed} is not the ${_places} places")
endif()
studio(2 _r melody recurrence --input "${WORK}/song.mgl" --params "{\"recall\": \"yes\"}")
if(NOT _r MATCHES "studio.usage.params")
    fail("a recall that is not a boolean: ${_r}")
endif()

# The mark on a copy. The first part of the song has id 1.
studio(0 _r edit hook --track 1 --start-bar 0 --end-bar 1 --input "${WORK}/song.mgl" --dry-run)
want("${_r}" "marked" declared_hook source)
want("${_r}" "measured" declared_hook state)
want("${_r}" "1" declared_hook mark last_bar)

# Refusals: no part, bars outside the song, nothing to clear, half a range, a range with --clear.
studio(5 _r edit hook --track 99999 --start-bar 0 --end-bar 1 --input "${WORK}/song.mgl" --dry-run)
studio(5 _r edit hook --track 1 --start-bar 0 --end-bar 99 --input "${WORK}/song.mgl" --dry-run)
studio(5 _r edit hook --clear --input "${WORK}/song.mgl" --dry-run)
if(NOT _r MATCHES "studio.validation.hook")
    fail("--clear without a mark: ${_r}")
endif()
studio(2 _r edit hook --track 1 --start-bar 0 --input "${WORK}/song.mgl" --dry-run)
if(NOT _r MATCHES "studio.usage.hook")
    fail("half a range: ${_r}")
endif()
studio(2 _r edit hook --clear --track 1 --input "${WORK}/song.mgl" --dry-run)
if(_failures GREATER 0)
    message(FATAL_ERROR "studio_hook_recurrence: ${_failures} failures")
endif()
message(STATUS "studio_hook_recurrence: OK")
