# MG-295: builds the reference production MIDI export of a generated piece with the CLI only (core-only build), for
# the independent SMF reader oracle. Also checks the deterministic re-export and the refusal of an existing folder.
# cmake -DCLI=<midigenesis> -DWORK=<dir> -DLANES=<lanes.json> -DMAP=<artmap.json> -P midi_export_test.cmake
cmake_minimum_required(VERSION 3.25)  # script mode: NEW policies (IN_LIST) on CMake 3.x too, as on CI
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
execute_process(COMMAND "${CLI}" generate --preset synthwave --seed 295 --form "intro:4,verse:8,chorus:8,outro:4"
                        --out "${WORK}/piece.mid" --project "${WORK}/piece.mgproj"
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "generate failed (${_rc}):\n${_out}\n${_err}")
endif()
foreach(_n IN ITEMS ref again)
    file(MAKE_DIRECTORY "${WORK}/${_n}")
    execute_process(COMMAND "${CLI}" midi-export "${WORK}/piece.mgproj" --dir "${WORK}/${_n}" --name piece
                            --articulations "${MAP}" --lanes "${LANES}"
                    RESULT_VARIABLE _rc OUTPUT_VARIABLE _out ERROR_VARIABLE _err)
    if(NOT _rc EQUAL 0)
        message(FATAL_ERROR "midi-export failed (${_rc}):\n${_out}\n${_err}")
    endif()
    set(_out_${_n} "${_out}")
endforeach()
foreach(_f piece.mid stems.json daw_import_checklist.md)
    if(NOT EXISTS "${WORK}/ref/piece/${_f}")
        message(FATAL_ERROR "missing ${_f}")
    endif()
    file(SHA256 "${WORK}/ref/piece/${_f}" _a)
    file(SHA256 "${WORK}/again/piece/${_f}" _b)
    if(NOT _a STREQUAL _b)
        message(FATAL_ERROR "re-export of ${_f} is not byte-identical")
    endif()
endforeach()
# MG-1091 (FR-006): the checklist names the export version and the qualified hosts, and claims no drag-and-drop or
# Open in REAPER handoff.
file(READ "${WORK}/ref/piece/daw_import_checklist.md" _cl)
string(FIND "${_cl}" "Qualified DAW hosts for SMF export version 3: none; every DAW is not run at this version." _at)
if(_at EQUAL -1)
    message(FATAL_ERROR "daw_import_checklist.md does not name the export version and qualified hosts")
endif()
foreach(_no "drag" "Open in REAPER")
    string(FIND "${_cl}" "${_no}" _at)
    if(NOT _at EQUAL -1)
        message(FATAL_ERROR "daw_import_checklist.md mentions '${_no}'")
    endif()
endforeach()
file(GLOB _stems "${WORK}/ref/piece/stems/*.mid")
list(LENGTH _stems _nstems)
if(_nstems LESS 2)
    message(FATAL_ERROR "expected per-track stems, found ${_nstems}")
endif()
# Default options: the song file equals the historical `generate` MIDI bytes.
file(MAKE_DIRECTORY "${WORK}/plain")
execute_process(COMMAND "${CLI}" midi-export "${WORK}/piece.mgproj" --dir "${WORK}/plain" --name piece
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _o ERROR_VARIABLE _e)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "plain midi-export failed (${_rc}):\n${_o}\n${_e}")
endif()
file(SHA256 "${WORK}/plain/piece/piece.mid" _plain)
file(SHA256 "${WORK}/piece.mid" _hist)
if(NOT _plain STREQUAL _hist)
    message(FATAL_ERROR "default production song differs from the historical MIDI export")
endif()
# An existing destination is refused (exit 3) and left untouched.
execute_process(COMMAND "${CLI}" midi-export "${WORK}/piece.mgproj" --dir "${WORK}/ref" --name piece
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _o ERROR_VARIABLE _e)
if(NOT _rc EQUAL 3 OR NOT _e MATCHES "production\\.exists")
    message(FATAL_ERROR "existing destination not refused (${_rc}): ${_e}")
endif()
# MG-1391 (FR-007): the checklist text may change, the exported bytes may not. The song file, both stems and stems.json
# of a small written-out song are pinned; daw_import_checklist.md is not. The values come from the build of fc642405e1
# (2026-12-24). A new value here means that songs exported earlier would differ: that needs a new SMF export version.
file(WRITE "${WORK}/small.mgl" [[MGL 1
COMPOSITION "Pinned Export"
KEY C_MAJOR
TEMPO 100
METER 4/4
SECTION A 2 BARS { TYPE VERSE; HARMONY plain }
HARMONY plain { C | F }
THEME TOP { MOTIF E5 F5; RHYTHM 1/1 1/1 }
THEME LOW { MOTIF C3 F2; RHYTHM 1/1 1/1 }
TRACK LEAD { ROLE LEAD; THEME TOP }
TRACK BASS { ROLE BASS; THEME LOW }
]])
file(MAKE_DIRECTORY "${WORK}/small")
execute_process(COMMAND "${CLI}" mgl compile "${WORK}/small.mgl" --seed 1 --out "${WORK}/small.mid" --project "${WORK}/small.mgproj"
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _o ERROR_VARIABLE _e)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "compile of the pinned song failed (${_rc}):\n${_o}\n${_e}")
endif()
execute_process(COMMAND "${CLI}" midi-export "${WORK}/small.mgproj" --dir "${WORK}/small" --name pin
                RESULT_VARIABLE _rc OUTPUT_VARIABLE _o ERROR_VARIABLE _e)
if(NOT _rc EQUAL 0)
    message(FATAL_ERROR "midi-export of the pinned song failed (${_rc}):\n${_o}\n${_e}")
endif()
foreach(_pin IN ITEMS
        "pin.mid=426985bc271d11890340cc16a71b78394e1832ad5d76692cdf913d08dbe33031"
        "stems/01-LEAD.mid=fb7e3b35d60e50bd93f98990bbd35a1abfd777c9335f7140e28459ebf0567364"
        "stems/02-BASS.mid=7c6993e6da40c1516d19f74e093da6a450cd7b356934fabe593ff06af2e80e41"
        "stems.json=d67a5950d40c040a2d10879702cd72f591d781999d6a8fb221bfb72b245662ee")
    string(REPLACE "=" ";" _pin "${_pin}")
    list(GET _pin 0 _f)
    list(GET _pin 1 _want)
    file(SHA256 "${WORK}/small/pin/${_f}" _have)
    if(NOT _have STREQUAL _want)
        message(FATAL_ERROR "the exported bytes of ${_f} changed: ${_have}, pinned ${_want}")
    endif()
endforeach()
message("${_out_ref}")
