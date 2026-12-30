# e2e.reference_song_planted (MG-127, SC-001): the check of the reference song fails on a copy of the bundle whose recorded
# bar count is 159 instead of 160, and names the bar count. The real bundle is only read.
#   cmake -DORACLE=<mg_oracle_stats> -DBUNDLE=<Composition_cli> -DWORK=<scratch dir> -P ReferenceSongPlanted.cmake
cmake_minimum_required(VERSION 3.25)
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
foreach(f full_composition.mid composition.json quality_report.json preview.wav)
    file(COPY "${BUNDLE}/${f}" DESTINATION "${WORK}")
endforeach()
file(READ "${BUNDLE}/musical_structure.json" structure)
string(JSON structure SET "${structure}" bars 159)
file(WRITE "${WORK}/musical_structure.json" "${structure}")
execute_process(COMMAND "${ORACLE}" reference-song "${WORK}" RESULT_VARIABLE rc OUTPUT_VARIABLE text ERROR_VARIABLE err)
file(REMOVE_RECURSE "${WORK}")
if(NOT rc STREQUAL "1" OR NOT text MATCHES "bar count is not 160")
    message(FATAL_ERROR "reference song planted: exit ${rc}, expected 1 with 'bar count is not 160'\n${text}\n${err}")
endif()
message("reference song planted: OK")
