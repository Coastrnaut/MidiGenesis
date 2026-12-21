# MG-2134 backlog.cap_0511.ac01_q1_q8_product_export: a plain song exported by the product passes Q3 and Q6 in both
# implementations. The product and the oracle are two programs; the oracle sees only the exported file.
# Inputs: -DCORE=<midigenesis_studio_core> -DORACLE=<mg_oracle_q1q8> -DSONG=<song.mgl> -DWORK=. Offline.
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/out" "${WORK}/song/export")
execute_process(COMMAND "${CORE}" studio export --input "${SONG}" --out "${WORK}/out" --format mid --json
                OUTPUT_VARIABLE out ERROR_VARIABLE err RESULT_VARIABLE rc TIMEOUT 300)
file(GLOB midi "${WORK}/out/*.mid")
list(LENGTH midi count)
if(NOT rc EQUAL 0 OR NOT count EQUAL 1)
    message(FATAL_ERROR "studio export: exit ${rc}, ${count} MIDI files: ${out}${err}")
endif()

# The events that this test is about must be in the file: title, key signature, key text and both section markers.
file(READ "${midi}" bytes HEX)
foreach(event "title:ff030c506c61696e204578706f7274" "key signature:ff5902" "key text:ff01" "marker VERSE:ff06055645525345"
              "marker CHORUS:ff060643484f525553")
    string(REGEX REPLACE "^(.*):(.*)$" "\\2" hex "${event}")
    string(FIND "${bytes}" "${hex}" found)
    if(found EQUAL -1)
        message(FATAL_ERROR "the export has no ${event}")
    endif()
endforeach()

# The song folder of PROTOCOL.md. Tracks follow the conductor in the order of the song text.
file(COPY_FILE "${midi}" "${WORK}/song/export/song.mid")
file(WRITE "${WORK}/song/log.tsv" "1\tstart\n2\tsent\tr1\n3\tanswered\tr1\n4\tend\n")
file(SHA256 "${WORK}/song/log.tsv" logHash)
file(SHA256 "${midi}" exportHash)
file(WRITE "${WORK}/song/receipt.tsv" "log_sha256\t${logHash}\nlog_lines\t4\nexport_sha256\t${exportHash}\n")
file(WRITE "${WORK}/song/table.tsv" "bpm\t120\nconductor\t0\nexpected_meta\tnone\n"
    "role\tlead\t1\t1\t0\t127\nrole\tbass\t2\t2\t0\t127\nrole\tpad\t3\t3\t0\t127\ndrums\tdrums\t4\t10\ndrum_note\t36\n"
    "section\tverse\t1\t16\nsection\tchorus\t17\t32\nrequired\tchorus\tlead\nrequired\tchorus\tbass\n"
    "required\tchorus\tpad\nrequired\tchorus\tdrums\n")

# Exit 0 means that both implementations gave the same eight verdicts, so one line per row speaks for both.
execute_process(COMMAND "${ORACLE}" score "${WORK}/song" OUTPUT_VARIABLE answer RESULT_VARIABLE rc TIMEOUT 60)
if(NOT rc EQUAL 0 OR NOT answer MATCHES "\nQ3 1\n" OR NOT answer MATCHES "\nQ6 1\n")
    message(FATAL_ERROR "exit ${rc}; Q3 and Q6 must be 1 in both implementations:\n${answer}")
endif()
message(STATUS "q1q8 product export: OK")
