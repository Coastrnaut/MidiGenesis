# MG-3986 FR-008/FR-013 and MG-4291 FR-013: the guides say which key texts a plan edit and a brief file read, what each
# section edit does, and how the critique check compares the place of a sentence. Each promise below stands exactly once in
# its guide. The behaviour itself is tested by ai.plan_edit_key, ai.plan_edit_section, ai.brief_key_text and
# core.critique_right_finding; this test keeps the words beside it. MG-4350 FR-010: the guides also say which branch a song
# opens on, how to get back to main, and what Export does when it can't write (behaviour: backlog.mg4350.ac05 and ac11).
#   cmake -DROOT=<repository> -P plan_and_critique_texts.cmake      Offline; reads two files.
cmake_minimum_required(VERSION 3.25)
set(_failures 0)

# The guide as one line: line breaks and the indent after them become one space, semicolons become commas (CMake would split the text at them).
function(read_guide path out)
    file(READ "${ROOT}/${path}" _text)
    string(REPLACE ";" "," _text "${_text}")
    string(REGEX REPLACE "[\r\n]+ *" " " _text "${_text}")
    set(${out} "${_text}" PARENT_SCOPE)
endfunction()

function(promise path sentence)
    read_guide("${path}" _text)
    string(REPLACE ";" "," sentence "${sentence}")
    string(FIND "${_text}" "${sentence}" _at)
    string(FIND "${_text}" "${sentence}" _last REVERSE)
    if(_at EQUAL -1)
        message("FAIL ${path}: missing: ${sentence}")
        math(EXPR _n "${_failures} + 1")
        set(_failures ${_n} PARENT_SCOPE)
    elseif(NOT _at EQUAL _last)
        message("FAIL ${path}: more than once: ${sentence}")
        math(EXPR _n "${_failures} + 1")
        set(_failures ${_n} PARENT_SCOPE)
    endif()
endfunction()

# MG-3986 FR-013: the key texts the Plan editor reads (guide) and the brief file reads (command guide).
set(_g docs/guides/ai-composer.md)
promise(${_g} "The **key** field takes a note with a mode (`F# minor`, `D minor`, `E dorian`, `E minor pentatonic`) or a short form (`F#m`, `Bb`, `B-flat`).")
promise(${_g} "A note alone is a major key: `E` is E major. If you empty the field, the plan's key stays; where your key and the plan's differ, the box decides. Any other text, such as `E and dark`, is refused.")
promise(docs/cli/README.md "its `key.value` can be `F#m`, `F# minor`, `B-flat` or `E`, which is E major, and a text that isn't one key is refused with `studio.validation.brief`")
# MG-3986 FR-008: the table of section edits, one row each.
promise(${_g} "| you rename a row, move it, or both | the row keeps its type, energy, harmony and other details")
promise(${_g} "| you exchange the names of two sections | the details stay with the row, not with the name |")
promise(${_g} "| you add a row with a new name | the section has a name and a length only |")
promise(${_g} "| you add a row with the name of a section that you removed | that section again, with its details |")
promise(${_g} "| you add a row with the old name of a section that you renamed | the section has a name and a length only |")
promise(${_g} "| two rows have the same name (capitals make no difference, except between two names that the AI's plan has itself) | refused, with both row numbers |")
promise(${_g} "| you remove a section that a track names | refused, also if another section now has its name |")
# MG-4291 FR-013: how the place of a sentence is compared (bars, section, track, the spellings of a range).
set(_c docs/cli/README.md)
promise(${_c} "A sentence with a place is compared with the critic's findings at that place. Its bars must be the bars of the finding")
promise(${_c} "A range of bars may be written with a hyphen, a long dash or a minus sign")
promise(${_c} "with \"to\" or \"through\", and with \"and\" for two bars that follow each other (\"bars 5 and 6\")")
promise(${_c} "A sentence that names only a section is compared with every finding that lies in that section. When a sentence with bars or a section also names a track, only the findings of that track count.")
promise(${_c} "A sentence that names a track without bars or a section is `not_checkable`, reason `track_without_place`")

# MG-4350 FR-010: the branch a song opens on, the way back to main, and Export that can't write.
promise(docs/guides/professional.md "A song opens on the branch that this window last showed, and the status line names the branch when it isn't main. The same command goes back to main.")
promise(docs/guides/professional.md "shows the song without changing it. An existing file is never overwritten; when nothing could be written, the window says why.")
# The troubleshooting guide says this in both of its parts on a crash.
read_guide(docs/guides/troubleshooting.md _text)
string(REGEX MATCHALL "shows the song without changing it[.] An existing file is never overwritten, when nothing could be written, the window says why[.]" _both "${_text}")
list(LENGTH _both _n)
if(NOT _n EQUAL 2)
    message("FAIL docs/guides/troubleshooting.md: what Export does when it can't write stands ${_n} times, expected 2")
    math(EXPR _failures "${_failures} + 1")
endif()

if(_failures GREATER 0)
    message(FATAL_ERROR "plan_and_critique_texts: ${_failures} promise(s) missing or doubled")
endif()
message(STATUS "plan_and_critique_texts: OK")
