cmake_minimum_required(VERSION 3.25)
# MG-4193 cli.midi_value_limits: `midigenesis export` (and `lanes export`, `pipeline --out`, `preview --out`) names every value it limits on the way into the MIDI file, and a
# valid song keeps its bytes. The projects are copied into WORK and exported there with relative names, as in the base run
# of research.md (fb5dd0b012: bad.mid had no such line; good.mid had the SHA-256 below).
#   cmake -DMG=<midigenesis> -DSRC=<source root> -DWORK=<dir> -P midi_value_limits.cmake
# PF-2: each expected line is looked for again in the output with that line taken out, and must be missing there.
foreach(v MG SRC WORK)
    if(NOT DEFINED ${v} OR "${${v}}" STREQUAL "")
        message(FATAL_ERROR "midi_value_limits: -D${v}=... is required")
    endif()
endforeach()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
file(COPY_FILE "${SRC}/tests/fixtures/midi_export/value-limits-bad.mgproj" "${WORK}/bad.mgproj")
file(COPY_FILE "${SRC}/tests/fixtures/midi_export/value-limits-good.mgproj" "${WORK}/good.mgproj")

# count(<text> <literal> <outvar>): occurrences of a literal string.
function(count text literal outvar)
    string(REPLACE "${literal}" "\n@@@\n" marked "${text}")
    string(REGEX MATCHALL "\n@@@\n" m "${marked}")
    list(LENGTH m n)
    set(${outvar} ${n} PARENT_SCOPE)
endfunction()

# expect(<label> <text> <literal> <want>): the literal occurs `want` times; PF-2 on the text without it.
function(expect label text literal want)
    count("${text}" "${literal}" n)
    if(NOT n EQUAL want)
        message(FATAL_ERROR "${label}: expected ${want} x '${literal}', got ${n}\n--- output\n${text}")
    endif()
    if(want GREATER 0)
        string(REPLACE "${literal}" "" planted "${text}")
        count("${planted}" "${literal}" p)
        if(NOT p EQUAL 0)
            message(FATAL_ERROR "${label}: PF-2 the planted copy without the line still matched")
        endif()
    endif()
endfunction()

# export(<name>): runs `midigenesis export <name>.mgproj --out <name>.mid` in WORK; sets <name>_out and <name>_err.
function(export name)
    execute_process(COMMAND "${MG}" export "${name}.mgproj" --out "${name}.mid" WORKING_DIRECTORY "${WORK}"
        RESULT_VARIABLE rc OUTPUT_VARIABLE out ERROR_VARIABLE err TIMEOUT 300)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "export ${name}.mgproj ended with ${rc}\n${out}${err}")
    endif()
    set(${name}_out "${out}" PARENT_SCOPE)
    set(${name}_err "${err}" PARENT_SCOPE)
endfunction()

# US1: the four planted values are limited and named (contracts/report-lines.md), the export still succeeds.
export(bad)
expect("bad.mid" "${bad_err}" "export_report: bad.mid items=4" 1)
expect("bad.mid" "${bad_err}" "midi_value_limited: track 2 'GTR': controller 7 200 at tick 0 (1.1.0) written as 127" 1)
expect("bad.mid" "${bad_err}" "midi_value_limited: track 2 'GTR': program 130 at tick 240 (1.1.240) written as 127" 1)
expect("bad.mid" "${bad_err}" "midi_value_limited: track 2 'GTR': pitch bend 9000 at tick 480 (1.2.0) written as 8191" 1)
expect("bad.mid" "${bad_err}" "midi_value_limited: track 2 'GTR': channel pressure 300 at tick 480 (1.2.0) written as 127" 1)
expect("bad.mid" "${bad_err}" "midi_value_limited: " 4)
expect("bad.mid" "${bad_err}" "export_drop: value_limited=4" 1)
expect("bad.mid" "${bad_out}" "wrote bad.mid sha256=" 1)
expect("bad.mid" "${bad_out}" "sha256=78bf601062214c9d0ab61f80580722304502055ff46e18e1ef88c1ed2d1bdf0d" 0)  # the base build's wrapped file

# FR-003: the lane export prints the same lines. Its lanes renumber the tracks and may leave out sounds and fixed mix
# controllers, so the check is on the bend (always written) and on the drop count matching the lines.
execute_process(COMMAND "${MG}" lanes export bad.mgproj --layout general-14 --out lanes.mid WORKING_DIRECTORY "${WORK}"
    RESULT_VARIABLE rc OUTPUT_VARIABLE lout ERROR_VARIABLE lerr TIMEOUT 300)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "lanes export bad.mgproj ended with ${rc}\n${lout}${lerr}")
endif()
expect("lanes.mid" "${lerr}" "pitch bend 9000 at tick 480 (1.2.0) written as 8191" 1)
count("${lerr}" "midi_value_limited: " lanesLimited)
expect("lanes.mid" "${lerr}" "export_drop: value_limited=${lanesLimited}\n" 1)

# FR-007: `pipeline --project --out` prints them too. Its one stage writes only the drum track, so the guitar track and its
# four values reach the file as they are. The file may hold other rewrites, so the header's count is not asked for.
# Planted: planted-4193-pipeline-preview-silent.patch (both commands write without a report) turns this and the next check red.
file(WRITE "${WORK}/drums.json" "{\"schema\":\"midigenesis.pipeline\",\"version\":1,\"seed\":7,\"startBar\":0,\"bars\":2,\"stages\":[{\"id\":\"d\",\"op\":\"generate\",\"strategy\":\"drums_rock\",\"role\":\"drums\"}],\"outputs\":[{\"layer\":\"d\",\"role\":\"drums\"}]}")
foreach(name bad good)
    execute_process(COMMAND "${MG}" pipeline drums.json --project "${name}.mgproj" --out "pipe-${name}.mid" WORKING_DIRECTORY "${WORK}"
        RESULT_VARIABLE rc OUTPUT_VARIABLE pout ERROR_VARIABLE perr TIMEOUT 300)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR "pipeline --project ${name}.mgproj ended with ${rc}\n${pout}${perr}")
    endif()
    expect("pipe-${name}.mid" "${pout}" "wrote pipe-${name}.mid" 1)
    if(name STREQUAL "good")
        expect("pipe-good.mid" "${perr}" "value_limited" 0)
        continue()
    endif()
    expect("pipe-bad.mid" "${perr}" "export_report: pipe-bad.mid items=" 1)
    expect("pipe-bad.mid" "${perr}" "midi_value_limited: track 2 'GTR': controller 7 200 at tick 0 (1.1.0) written as 127" 1)
    expect("pipe-bad.mid" "${perr}" "midi_value_limited: track 2 'GTR': program 130 at tick 240 (1.1.240) written as 127" 1)
    expect("pipe-bad.mid" "${perr}" "midi_value_limited: track 2 'GTR': pitch bend 9000 at tick 480 (1.2.0) written as 8191" 1)
    expect("pipe-bad.mid" "${perr}" "midi_value_limited: track 2 'GTR': channel pressure 300 at tick 480 (1.2.0) written as 127" 1)
    expect("pipe-bad.mid" "${perr}" "midi_value_limited: " 4)
    expect("pipe-bad.mid" "${perr}" "export_drop: value_limited=4" 1)
endforeach()

# FR-007: `preview --out` prints the same export report. A preview holds only the notes of one engine, which stay in range, so
# no command line gives it a limited value; the report is shown by its other kind, a key a MIDI file cannot name (D dorian).
execute_process(COMMAND "${MG}" preview contour_arch --seed 3 --key D:dorian --out preview.mid WORKING_DIRECTORY "${WORK}"
    RESULT_VARIABLE rc OUTPUT_VARIABLE vout ERROR_VARIABLE verr TIMEOUT 300)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "preview --key D:dorian ended with ${rc}\n${vout}${verr}")
endif()
expect("preview.mid" "${vout}" "wrote preview.mid" 1)
expect("preview.mid" "${verr}" "export_report: preview.mid items=" 1)
expect("preview.mid" "${verr}" "midi_key_approximated: " 1)
expect("preview.mid" "${verr}" "export_drop: key_change=1" 1)

# FR-007: `recipes compose --out` and `seam-preview --out` print it too. Their songs hold no value out of range, so the key a
# MIDI file cannot name shows the report again. (`additive-compare --out` writes one drum pattern in C major and has nothing
# to report; cli.midi_writers_report checks that it prints the report.) Planted: planted-4193-more-writers-silent.patch.
file(READ "${SRC}/tests/fixtures/recipes/custom_valid.json" recipe)
string(JSON recipe SET "${recipe}" key scale "\"dorian\"")
file(WRITE "${WORK}/recipe.json" "${recipe}")
execute_process(COMMAND "${MG}" recipes compose --file recipe.json --seed 3 --out recipe.mid WORKING_DIRECTORY "${WORK}"
    RESULT_VARIABLE rc OUTPUT_VARIABLE rout ERROR_VARIABLE rerr TIMEOUT 300)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "recipes compose in A dorian ended with ${rc}\n${rout}${rerr}")
endif()
expect("recipe.mid" "${rout}" "wrote recipe.mid" 1)
expect("recipe.mid" "${rerr}" "export_report: recipe.mid items=" 1)
expect("recipe.mid" "${rerr}" "midi_key_approximated: " 1)

file(WRITE "${WORK}/two.mgl" "MGL 1\nTEMPO 120\nMETER 4/4\nKEY D_DORIAN\nSECTION A 4 BARS\nSECTION B 4 BARS\nHARMONY { Dm }\nTRACK Hook { ENGINE contour_arch; ROLE lead }\nTRACK Low { ENGINE bass_root_fifth; ROLE bass }\n")
execute_process(COMMAND "${MG}" mgl compile two.mgl --seed 5 --out two.mid --project two.mgproj WORKING_DIRECTORY "${WORK}"
    RESULT_VARIABLE rc OUTPUT_VARIABLE sout ERROR_VARIABLE serr TIMEOUT 300)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "mgl compile two.mgl ended with ${rc}\n${sout}${serr}")
endif()
execute_process(COMMAND "${MG}" seam-preview --seam 1 --out takes two.mgproj WORKING_DIRECTORY "${WORK}"
    RESULT_VARIABLE rc OUTPUT_VARIABLE sout ERROR_VARIABLE serr TIMEOUT 300)
if(NOT rc EQUAL 0)
    message(FATAL_ERROR "seam-preview in D dorian ended with ${rc}\n${sout}${serr}")
endif()
foreach(take untouched tension texture combined)
    expect("${take}.mid" "${serr}" "export_report: ${take}.mid items=" 1)
    expect("audition-${take}.mid" "${serr}" "export_report: audition-${take}.mid items=" 1)
endforeach()
expect("takes" "${serr}" "midi_key_approximated: " 8)
expect("takes" "${sout}" "export_report" 0)

# US3: the valid twin keeps the bytes of the base build and gives no such line.
export(good)
expect("good.mid" "${good_out}" "wrote good.mid sha256=3500eff0a32be7d75180a66b724029e8bb81a60cee1aa3dbfcdf1267abe468c4" 1)
expect("good.mid" "${good_err}" "midi_value_limited" 0)
expect("good.mid" "${good_err}" "value_limited" 0)
file(SHA256 "${WORK}/good.mid" sum)
if(NOT sum STREQUAL "3500eff0a32be7d75180a66b724029e8bb81a60cee1aa3dbfcdf1267abe468c4")
    message(FATAL_ERROR "good.mid: the bytes changed (${sum})")
endif()
message(STATUS "midi_value_limits: OK")
