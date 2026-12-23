# MG-4141: an edit that changes no note is a no-op in the writer. The receipt names the bytes that are written (AC-1),
# a chart just under the size limit takes --transpose 0 (AC-2), a parent that already holds overlapping same-pitch
# notes can be written unchanged (AC-4), and a drum lane keeps its bytes and gets no register note (AC-4).
# Planted fault for each part: the code of fb5dd0b012 (candidate hashes in the receipt, chart.write.size,
# chart.write.overlap on rows that are not written).
# Inputs: -DEXE= (midigenesis) -DFIXTURE= (funk-002.mgchart) -DDIR=
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${DIR}")
file(MAKE_DIRECTORY "${DIR}")
function(run expected)
    execute_process(COMMAND "${EXE}" ${ARGN} RESULT_VARIABLE status OUTPUT_VARIABLE reply ERROR_VARIABLE err)
    if(NOT status STREQUAL "${expected}")
        message(FATAL_ERROR "midigenesis ${ARGN}: expected ${expected}, got ${status}\n${reply}\n${err}")
    endif()
    set(out "${reply}" PARENT_SCOPE)
    set(err "${err}" PARENT_SCOPE)
endfunction()
# same(WHAT FILE PARENT_SHA): the written file has the parent's bytes, the reply says unchanged and names them, and
# nothing is printed on stderr.
function(same what file parent)
    file(SHA256 "${file}" written)
    string(JSON digest GET "${out}" source_sha256)
    string(JSON unchanged ERROR_VARIABLE none GET "${out}" unchanged)
    if(NOT written STREQUAL parent OR NOT digest STREQUAL parent OR NOT unchanged STREQUAL "ON")
        message(FATAL_ERROR "${what}: expected the parent's bytes and unchanged (written ${written}, reported ${digest}, "
                            "parent ${parent}, unchanged '${unchanged}')")
    endif()
    if(NOT err STREQUAL "")
        message(FATAL_ERROR "${what}: a no-op printed to stderr: ${err}")
    endif()
endfunction()
file(SHA256 "${FIXTURE}" parent)

# AC-1: with a protection record the receipt's hashes are those of the written file and of its MIDI export.
run(0 chart-extract "${FIXTURE}" --dialect funk --section 3 --lane BASS --boundary-policy preserve --out "${DIR}/s3.json")
string(JSON begin GET "${out}" begin_tick)  # stdout holds the whole extraction, --out the request
string(JSON end GET "${out}" end_tick)
math(EXPR span "${end} - ${begin}")
# The writer hashes the record without its sha256 field, written compact with keys in name order (protectionHash).
set(body "{\"lane\":\"BASS\",\"parent_sha256\":\"${parent}\",\"section\":3,\"spans\":[{\"end\":${span},\"start\":0}]}")
file(WRITE "${DIR}/protection-body.json" "${body}")
file(SHA256 "${DIR}/protection-body.json" bodySha)
file(READ "${DIR}/s3.json" req)
string(JSON req SET "${req}" protection "${body}")
string(JSON req SET "${req}" protection sha256 "\"${bodySha}\"")
file(WRITE "${DIR}/s3-protected.json" "${req}")
run(0 chart-write "${DIR}/s3-protected.json" --base "${FIXTURE}" --transpose 0 --out "${DIR}/protected.mgchart")
same("protected no-op" "${DIR}/protected.mgchart" "${parent}")
string(JSON receiptSource GET "${out}" receipt source_sha256)
string(JSON receiptMidi GET "${out}" receipt midi_sha256)
string(JSON receiptProtection GET "${out}" receipt protection_sha256)
set(reply "${out}")
# The writer's MIDI has the dialect's own credit line; midi-export writes "MG Chart" unless it is told another one.
run(0 midi-export "${DIR}/protected.mgchart" --dialect funk --credit "Composed by Claude, 2026-12-13" --out "${DIR}/protected.mid")
file(SHA256 "${DIR}/protected.mid" midiSha)
if(NOT receiptSource STREQUAL parent OR NOT receiptMidi STREQUAL midiSha OR NOT receiptProtection STREQUAL bodySha)
    message(FATAL_ERROR "the receipt names bytes that were not written: source ${receiptSource} (file ${parent}), "
                        "midi ${receiptMidi} (export ${midiSha}), protection ${receiptProtection} (${bodySha})\n${reply}")
endif()

# AC-2: a chart 64 bytes under the 262144-byte limit (funk-002 after comment lines) takes --transpose 0; the TAKE line
# that today's code builds would carry the candidate over the limit.
file(READ "${FIXTURE}" text)
string(REGEX REPLACE "\n$" "" text "${text}")  # CONFIGURE below ends the file with a line end of its own
string(LENGTH "${text}" size)
math(EXPR missing "262144 - 64 - ${size} - 1")
string(REPEAT "x" 98 filler)
set(pad "")
while(missing GREATER 100)
    string(APPEND pad "#${filler}\n")
    math(EXPR missing "${missing} - 100")
endwhile()
math(EXPR rest "${missing} - 2")
string(REPEAT "x" ${rest} tail)
string(APPEND pad "#${tail}\n")
# file(WRITE) would write each line end as two bytes on Windows. The text has no @NAME@ that CONFIGURE could replace.
file(CONFIGURE OUTPUT "${DIR}/large.mgchart" CONTENT "${pad}${text}" @ONLY NEWLINE_STYLE LF)
file(SIZE "${DIR}/large.mgchart" largeSize)
if(NOT largeSize EQUAL 262080)
    message(FATAL_ERROR "the padded chart has ${largeSize} bytes, expected 262080")
endif()
file(SHA256 "${DIR}/large.mgchart" large)
run(0 chart-extract "${DIR}/large.mgchart" --dialect funk --section 3 --lane BASS --boundary-policy preserve --out "${DIR}/large.json")
run(0 chart-write "${DIR}/large.json" --base "${DIR}/large.mgchart" --transpose 0 --out "${DIR}/large-out.mgchart")
same("near-limit no-op" "${DIR}/large-out.mgchart" "${large}")

# AC-4: a parent whose two BASS patterns overlap on A1 is written back unchanged. The reader ends the first note before the
# second starts, so only an edit can make notes overlap: a longer first note is still refused with chart.write.overlap.
file(WRITE "${DIR}/overlap.mgchart" "# MG-4141 synthetic fixture: two BASS patterns whose A1 notes overlap. Written for the tests only.
SONG \"Overlap Fixture\"
TEMPO 100
METRE 4/4
KEY A B C# D E F# G

PAT low BASS
M @90 A1 8 r 8
M r 16

PAT late BASS
M @80 r 2 A1 8 r 6
M r 16

SECTION \"One\" bars=2
1-2 low, late

END OF SONG
")
file(SHA256 "${DIR}/overlap.mgchart" overlapParent)
run(0 chart-extract "${DIR}/overlap.mgchart" --dialect funk --section 1 --lane BASS --boundary-policy preserve --out "${DIR}/ov.json")
run(0 chart-write "${DIR}/ov.json" --base "${DIR}/overlap.mgchart" --out "${DIR}/ov-out.mgchart")
same("parent with overlapping notes" "${DIR}/ov-out.mgchart" "${overlapParent}")
file(READ "${DIR}/ov.json" longer)
string(JSON first GET "${longer}" notes 0 duration)
string(JSON second GET "${longer}" notes 1 start)
if(NOT first LESS second)
    message(FATAL_ERROR "the reader left the first note ${first} ticks long, the second starts at ${second}")
endif()
string(JSON longer SET "${longer}" notes 0 duration 480)
file(WRITE "${DIR}/ov-longer.json" "${longer}")
run(5 chart-write "${DIR}/ov-longer.json" --base "${DIR}/overlap.mgchart" --out "${DIR}/ov-long.mgchart")
if(NOT err MATCHES "chart\\.write\\.overlap" OR EXISTS "${DIR}/ov-long.mgchart")
    message(FATAL_ERROR "an edit that makes two notes of one pitch overlap must stay refused with chart.write.overlap: ${err}")
endif()

# AC-4: a drum lane. The unchanged KICK extraction keeps the parent's bytes; a KICK velocity edit prints no register note.
run(0 chart-extract "${FIXTURE}" --dialect funk --section 3 --lane KICK --boundary-policy preserve --out "${DIR}/kick.json")
run(0 chart-write "${DIR}/kick.json" --base "${FIXTURE}" --out "${DIR}/kick.mgchart")
same("drum-lane no-op" "${DIR}/kick.mgchart" "${parent}")
file(READ "${DIR}/kick.json" kick)
string(JSON velocity GET "${kick}" notes 0 velocity)
if(velocity EQUAL 90)
    set(velocity 91)
else()
    set(velocity 90)
endif()
string(JSON kick SET "${kick}" notes 0 velocity ${velocity})
file(WRITE "${DIR}/kick-edit.json" "${kick}")
run(0 chart-write "${DIR}/kick-edit.json" --base "${FIXTURE}" --out "${DIR}/kick-edit.mgchart")
file(SHA256 "${DIR}/kick-edit.mgchart" kickEdited)
string(JSON overlaps ERROR_VARIABLE noOverlaps GET "${out}" register_overlaps)
if(kickEdited STREQUAL parent OR NOT err STREQUAL "" OR NOT noOverlaps)
    message(FATAL_ERROR "a KICK edit: expected a new file, no register note and no register_overlaps: ${err}")
endif()
message(STATUS "chart_noop_receipt: OK")
