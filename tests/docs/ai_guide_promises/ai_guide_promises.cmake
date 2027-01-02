# docs.mg_4554_budget_text, docs.mg_4558_ai_guide_text and docs.mg_4405_save_and_close_text: the AI guide says what the studio
# does when a role has less than one turn of tokens left; that the status bar counts requests with no known outcome and a role's model
# change is named before its send; that Save & close closes the studio, and what happens when it can't. On the page, then on a copy without it.
# Script mode: cmake -DSRC=<repo root> -DWORK=<folder for the copies> -DWHICH=4554|4558|4405 -P ai_guide_promises.cmake
cmake_minimum_required(VERSION 3.25)

if(NOT CMAKE_SCRIPT_MODE_FILE)
    foreach(_which IN ITEMS "4554|mg_4554_budget_text" "4558|mg_4558_ai_guide_text" "4405|mg_4405_save_and_close_text")
        string(REPLACE "|" ";" _which "${_which}")
        list(GET _which 0 _id)
        list(GET _which 1 _name)
        add_test(NAME docs.${_name} COMMAND ${CMAKE_COMMAND} "-DSRC=${PROJECT_SOURCE_DIR}" "-DWHICH=${_id}"
            "-DWORK=${CMAKE_BINARY_DIR}/docs/ai_guide_promises_${_id}" -P "${CMAKE_CURRENT_LIST_FILE}")
        set_tests_properties(docs.${_name} PROPERTIES LABELS docs TIMEOUT 60)
    endforeach()
    return()
endif()

set(_document "${SRC}/docs/guides/ai-composer.md")
if(WHICH STREQUAL "4554")
    # MG-4950 FR-007 replaced MG-4554's sentence (tools are left out below two turns, not one).
    set(_statements "When a role's tokens left are below two turns, its request is sent without tools and asks for the answer, so no tool round is paid for without an answer after it.")
elseif(WHICH STREQUAL "4558")
    set(_statements "a request whose outcome is uncertain is never resent by itself. The status bar counts such requests of the open song folder, and a role's model change is named before its send.")
elseif(WHICH STREQUAL "4405")
    set(_statements "**Save & close** pauses new work, records the open tasks and closes the studio."
        "if it can't (the song can't be saved, or you go back at a question), Run controls say that it stayed open, and that the run is paused when it is")
else()
    message(FATAL_ERROR "ai_guide_promises: WHICH must be 4554, 4558 or 4405, got '${WHICH}'")
endif()

# Line breaks become spaces and runs of spaces one space.
macro(flatten var)
    string(REPLACE "\n" " " ${var} "${${var}}")
    string(FIND "${${var}}" "  " _twice)
    while(NOT _twice EQUAL -1)
        string(REPLACE "  " " " ${var} "${${var}}")
        string(FIND "${${var}}" "  " _twice)
    endwhile()
endmacro()

# Sets `result` to what is wrong with the document `file`, or to an empty text.
function(missing_statement file result)
    set(${result} "" PARENT_SCOPE)
    if(NOT EXISTS "${file}")
        set(${result} "${file}: the document is missing" PARENT_SCOPE)
        return()
    endif()
    file(READ "${file}" text)
    string(REPLACE "\r\n" "\n" text "${text}")
    flatten(text)
    foreach(statement IN LISTS _statements)
        string(FIND "${text}" "${statement}" at)
        if(at EQUAL -1)
            set(${result} "${file}: missing statement: ${statement}" PARENT_SCOPE)
            return()
        endif()
    endforeach()
endfunction()

missing_statement("${_document}" problem)
if(problem)
    message(FATAL_ERROR "ai_guide_promises ${WHICH}: ${problem}")
endif()

# Planted copy: the page without the statement must be refused.
file(READ "${_document}" good)
string(REPLACE "\r\n" "\n" good "${good}")
flatten(good)
foreach(statement IN LISTS _statements)
    string(REPLACE "${statement}" "" bad "${good}")
    file(WRITE "${WORK}/copy.md" "${bad}")
    missing_statement("${WORK}/copy.md" problem)
    if(NOT problem STREQUAL "${WORK}/copy.md: missing statement: ${statement}")
        message(FATAL_ERROR "ai_guide_promises ${WHICH}: a copy without the statement gave '${problem}'")
    endif()
endforeach()
message("ai_guide_promises ${WHICH}: OK")
