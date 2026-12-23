cmake_minimum_required(VERSION 3.25)
# evidence.record_scan_<mode> (MG-1324, faults found by an independent reader on 2026-12-23): `mg_evidence record-scan`
# never calls a record clean when it could not read all of it, and finds leaks in the forms the first version missed.
# Planted files only; every key-like value is assembled at run time. No provider, CLI or network.
#   cmake -DEXE=<mg_evidence> -DHEX2BIN=<mg_kit_hex2bin> -DSRC=<this folder> -DWORK=<dir> -DMODE=<mode> -P not_clean.cmake
#   unreadable     a folder and a file the system does not open: named, the rest still scanned, exit 7. Root can read a
#                  locked file, so the test then reports SKIPPED with the reason (CTest: SKIP_REGULAR_EXPRESSION)
#   personal_list  a list with a byte order mark or in UTF-16 is used in full; a list that is no text is refused
#   utf16          leaks in UTF-16 files (both byte orders, with and without mark, ASCII appended) are found
#   compressed     compressed, damaged and unknown files, also inside a stored zip, are named as not checked, exit 7
#   paths          file:// and editor URLs, paths after ':' and after an option are hits; web URLs and relative paths not
#   secrets        named secrets, request ids and names inside escaped text or single quotes are hits
#   names          a leak in a file or folder name is a hit on line 0 and the name is not printed
#   links          a linked folder is named as not checked, not followed
#   colours        leaks beside or inside terminal colour codes, raw or written as escapes, and overstruck text are hits
#   length_bytes   a leak directly behind the length byte of a MIDI event or a zip comment, or directly before the time of
#                  the next event or the name of the next WAV field, is a hit, also when that byte is a letter or a digit
#   accented       a name with accents given with --account or --computer is found in the spelling given; the other
#                  spellings count only through the personal list; a name that is no readable text is refused, not "checked";
#                  paths with accents still reach --personal, the record and the commands that open a path as it is given
set(failures "")
set(skipped "")
set(NAMES --account plantedacct --computer plantedhost)
string(CONCAT PASS "hunter" "2hunter" "2planted")
set(REQ "req_ABCDEFGHIJKLMNOPQRSTUVWX")
set(R "${WORK}/record")

# lock(path) takes away the right to read; unlock gives it back (Windows: icacls by its System32 path, else chmod)
if(CMAKE_HOST_WIN32)
    find_program(ICACLS NAMES icacls HINTS "$ENV{SystemRoot}/System32" "C:/Windows/System32")
endif()
function(lock path)
    if(CMAKE_HOST_WIN32)
        file(TO_NATIVE_PATH "${path}" native)
        execute_process(COMMAND "${ICACLS}" "${native}" /deny "*S-1-1-0:(RD)" OUTPUT_QUIET ERROR_QUIET)
    else()
        execute_process(COMMAND chmod 000 "${path}")
    endif()
endfunction()
function(unlock path)
    if(CMAKE_HOST_WIN32)
        file(TO_NATIVE_PATH "${path}" native)
        execute_process(COMMAND "${ICACLS}" "${native}" /remove:d "*S-1-1-0" OUTPUT_QUIET ERROR_QUIET)
    else()
        execute_process(COMMAND chmod 755 "${path}")
    endif()
endfunction()
if(MODE STREQUAL "unreadable")  # a run that was stopped may have left them locked
    foreach(p "${R}/locked" "${WORK}/quiet/locked" "${WORK}/onefile/shut.txt")
        if(EXISTS "${p}")
            unlock("${p}")
        endif()
    endforeach()
endif()
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")

function(fail msg)  # called at top level only (from there or from a macro)
    list(APPEND failures "${msg}")
    set(failures "${failures}" PARENT_SCOPE)
endfunction()
function(scan)
    execute_process(COMMAND "${EXE}" record-scan ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e
                    WORKING_DIRECTORY "${WORK}" TIMEOUT 120)
    string(REPLACE "\r" "" t "${o}${e}")
    set(rc "${rc}" PARENT_SCOPE)
    set(text "${t}" PARENT_SCOPE)
endfunction()
# the last scan ended with this exit code and printed exactly these hit and not-checked lines (sorted by the test)
macro(expect label code)
    string(REGEX MATCHALL "[^\n]*: (key|request_id|absolute_path|personal|not checked \\([a-z]+\\))\n" got "${text}")
    list(TRANSFORM got STRIP)
    list(SORT got)
    set(want "${ARGN}")
    list(SORT want)
    if(NOT rc STREQUAL "${code}" OR NOT "${got}" STREQUAL "${want}")
        fail("${label}: exit ${rc}, want ${code}; lines [${got}], want [${want}]: ${text}")
    endif()
    if(NOT rc STREQUAL "0" AND text MATCHES "[^0-9]0 hits")
        fail("${label}: the report says 0 hits: ${text}")
    endif()
    foreach(s "${PASS}" "${REQ}" plantedacct plantedhost PLANTEDHOST ListEntryOne)
        string(FIND "${text}" "${s}" at)
        if(NOT at EQUAL -1)
            fail("${label}: the report holds a planted string")
        endif()
    endforeach()
endmacro()
# writes ASCII text as UTF-16: order le or be, mark ON or OFF; `tail` is appended as plain ASCII
function(write_utf16 path order mark ascii tail)
    file(WRITE "${WORK}/part.txt" "${ascii}")
    file(READ "${WORK}/part.txt" hex HEX)
    if(order STREQUAL "le")
        string(REGEX REPLACE "(..)" "\\1 00 " hex "${hex}")
        set(bom "ff fe ")
    else()
        string(REGEX REPLACE "(..)" "00 \\1 " hex "${hex}")
        set(bom "fe ff ")
    endif()
    if(mark)
        string(PREPEND hex "${bom}")
    endif()
    if(NOT tail STREQUAL "")
        file(WRITE "${WORK}/part.txt" "${tail}")
        file(READ "${WORK}/part.txt" more HEX)
        string(REGEX REPLACE "(..)" "\\1 " more "${more}")
        string(REPLACE "0d " "" more "${more}")  # file(WRITE) adds it on Windows; the number of bytes matters here
        string(APPEND hex "${more}")
    endif()
    file(WRITE "${WORK}/part.hex" "${hex}\n")
    execute_process(COMMAND "${HEX2BIN}" "${WORK}/part.hex" "${path}" RESULT_VARIABLE hr)
    if(NOT hr EQUAL 0)
        message(FATAL_ERROR "mg_kit_hex2bin failed for ${path}")
    endif()
endfunction()
function(write_hex path hex)
    file(WRITE "${WORK}/part.hex" "${hex}\n")
    execute_process(COMMAND "${HEX2BIN}" "${WORK}/part.hex" "${path}" RESULT_VARIABLE hr)
    if(NOT hr EQUAL 0)
        message(FATAL_ERROR "mg_kit_hex2bin failed for ${path}")
    endif()
endfunction()

if(MODE STREQUAL "unreadable")
    # the locked folder comes before the leak in name order
    file(WRITE "${R}/a.txt" "a clean line\n")
    file(WRITE "${R}/locked/inner.txt" "opened /home/someone/inner\n")
    file(WRITE "${R}/z/leak.txt" "opened /home/someone/file\n")
    file(WRITE "${WORK}/quiet/a.txt" "a clean line\n")
    file(WRITE "${WORK}/quiet/locked/inner.txt" "opened /home/someone/inner\n")
    file(WRITE "${WORK}/onefile/a.txt" "a clean line\n")
    file(WRITE "${WORK}/onefile/shut.txt" "opened /home/someone/inner\n")
    lock("${R}/locked")
    lock("${WORK}/quiet/locked")
    lock("${WORK}/onefile/shut.txt")
    # Root (and, with some rights, an administrator) still reads them: those parts are skipped with the reason at the end.
    file(GLOB seen "${R}/locked/*" "${WORK}/quiet/locked/*")
    execute_process(COMMAND "${CMAKE_COMMAND}" -E cat "${WORK}/onefile/shut.txt" OUTPUT_VARIABLE shut ERROR_QUIET)
    if(seen)
        list(APPEND skipped "the locked folders")
    else()
        scan("${R}" ${NAMES})
        expect("a locked folder beside a leak" 7 "locked: not checked (unreadable)" "z/leak.txt:1: absolute_path")
        scan("${WORK}/quiet" ${NAMES})
        expect("a locked folder and no leak" 7 "locked: not checked (unreadable)")
    endif()
    if(shut MATCHES "opened")
        list(APPEND skipped "the locked file")
    else()
        scan("${WORK}/onefile" ${NAMES})
        expect("a locked file" 7 "shut.txt: not checked (unreadable)")
    endif()
    if(CMAKE_HOST_WIN32)  # a file another program holds open without sharing: nobody reads it, an administrator neither
        file(WRITE "${WORK}/held/a.txt" "a clean line\n")
        file(WRITE "${WORK}/held/busy.txt" "opened /home/someone/inner\n")
        file(WRITE "${WORK}/held.ps1" [==[
param($exe, $dir)
$ErrorActionPreference = 'Stop'
$held = [IO.File]::Open("$dir\busy.txt", 'Open', 'Read', 'None')
& $exe record-scan $dir --account plantedacct --computer plantedhost
$code = $LASTEXITCODE
$held.Close()
exit $code
]==])
        find_program(POWERSHELL NAMES powershell HINTS "$ENV{SystemRoot}/System32/WindowsPowerShell/v1.0" REQUIRED)
        execute_process(COMMAND "${POWERSHELL}" -NoProfile -NonInteractive -ExecutionPolicy Bypass -File "${WORK}/held.ps1" "${EXE}" "${WORK}/held"
                        RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 120)
        string(REPLACE "\r" "" text "${o}${e}")
        expect("a file held open by another program" 7 "busy.txt: not checked (unreadable)")
    endif()
    unlock("${R}/locked")
    unlock("${WORK}/quiet/locked")
    unlock("${WORK}/onefile/shut.txt")
elseif(MODE STREQUAL "personal_list")
    file(WRITE "${R}/note.txt" "ListEntryOne was here\n")
    string(ASCII 239 187 191 BOM)
    file(WRITE "${WORK}/utf8.txt" "${BOM}ListEntryOne\n")
    file(WRITE "${WORK}/utf8-comment.txt" "${BOM}# my list\nListEntryOne\n")
    write_utf16("${WORK}/le.txt" le ON "ListEntryOne\r\n" "")
    write_utf16("${WORK}/be.txt" be ON "ListEntryOne\r\n" "")
    write_utf16("${WORK}/le-plain.txt" le OFF "ListEntryOne\r\n" "")
    write_utf16("${WORK}/be-plain.txt" be OFF "ListEntryOne\r\n" "")
    foreach(list utf8 utf8-comment le be le-plain be-plain)
        scan("${R}" --personal "${WORK}/${list}.txt" ${NAMES})
        expect("the list ${list}" 5 "note.txt:1: personal")
        scan("${R}" --personal "${WORK}/${list}.txt" ${NAMES} --json)
        if(NOT text MATCHES "\"personal_list\": *1[,\n]")
            fail("the list ${list}: not one entry: ${text}")
        endif()
    endforeach()
    write_hex("${WORK}/broken.txt" "ff fe 4c")
    scan("${R}" --personal "${WORK}/broken.txt" ${NAMES} --json)
    if(NOT rc STREQUAL "7" OR NOT text MATCHES "evidence.record_scan.input")
        fail("a list that is no text: exit ${rc}: ${text}")
    endif()
elseif(MODE STREQUAL "utf16")
    set(LEAKS "a clean line\r\nid ${REQ}\r\nsaved to C:/Users/planted/x\r\nmade by plantedacct\r\npassword = ${PASS}\r\n")
    file(MAKE_DIRECTORY "${R}" "${WORK}/clean16")
    write_utf16("${R}/le.log" le ON "${LEAKS}" "")
    write_utf16("${R}/be.log" be ON "${LEAKS}" "")
    write_utf16("${R}/le-plain.log" le OFF "${LEAKS}" "")
    write_utf16("${R}/be-plain.log" be OFF "${LEAKS}" "")
    write_utf16("${R}/mixed.log" le ON "ok\n" "opened /home/someone/file\n")  # an even number of ASCII bytes
    set(want "mixed.log:2: absolute_path")
    foreach(f le be le-plain be-plain)
        list(APPEND want "${f}.log:2: request_id" "${f}.log:3: absolute_path" "${f}.log:4: personal" "${f}.log:5: key")
    endforeach()
    scan("${R}" ${NAMES})
    expect("UTF-16 files" 5 ${want})
    write_utf16("${WORK}/clean16/le.log" le ON "a clean line\r\nanother\r\n" "")
    write_utf16("${WORK}/clean16/be-plain.log" be OFF "a clean line\r\nanother\r\n" "")
    scan("${WORK}/clean16" ${NAMES})
    expect("clean UTF-16 files" 0)
    if(NOT text MATCHES "record scan: 2 files, 0 hits")
        fail("clean UTF-16 files are not counted as read: ${text}")
    endif()
elseif(MODE STREQUAL "compressed")
    file(WRITE "${WORK}/src/a.txt" "opened /home/someone/file, opened /home/someone/file, opened /home/someone/file\n")
    # one record per case, each with a clean file beside the part that cannot be read
    macro(one name reason)
        file(WRITE "${WORK}/${name}.d/clean.txt" "a clean line\n")
        file(RENAME "${WORK}/made" "${WORK}/${name}.d/${name}")
        scan("${WORK}/${name}.d" ${NAMES})
        expect("${name}" 7 "${name}: not checked (${reason})" ${ARGN})
        if(NOT text MATCHES "NOT COMPLETE, 1 part not checked; 1 files read")
            fail("${name}: no NOT COMPLETE summary: ${text}")
        endif()
    endmacro()
    foreach(kind "Zstd|a.txt.zst" "XZ|a.txt.xz" "BZip2|a.txt.bz2" "GZip|a.txt.gz" "Zstd|zstd.bin" "XZ|xz.bin" "BZip2|bzip2.bin")
        string(REPLACE "|" ";" kind "${kind}")
        list(GET kind 0 how)
        list(GET kind 1 name)
        file(ARCHIVE_CREATE OUTPUT "${WORK}/made" PATHS "${WORK}/src/a.txt" FORMAT raw COMPRESSION ${how})
        one("${name}" compressed)
    endforeach()
    file(ARCHIVE_CREATE OUTPUT "${WORK}/made" PATHS "${WORK}/src/a.txt" FORMAT 7zip)
    one(seven.bin compressed)
    file(ARCHIVE_CREATE OUTPUT "${WORK}/made" PATHS "${WORK}/src/a.txt" FORMAT zip)
    file(COPY_FILE "${WORK}/made" "${WORK}/whole.zip")
    one(deflated.zip compressed)
    # the same zip cut short: its list of entries is gone
    file(READ "${WORK}/whole.zip" hex LIMIT 60 HEX)
    string(REGEX REPLACE "(..)" "\\1 " hex "${hex}")
    write_hex("${WORK}/made" "${hex}")
    one(cut.zip compressed)
    write_hex("${WORK}/made" "52 61 72 21 1a 07 01 00 33 92 b5 e5")
    one(rar.bin compressed)
    write_hex("${WORK}/made" "8b 02 80 61 20 63 6c 65 61 6e 03")
    one(page.br compressed)
    write_hex("${WORK}/made" "01 02 03 00 ff 80 41 42 00 05 07 fe")
    one(blob.bin format)
    write_hex("${WORK}/made" "63 61 66 e9 20 6f 70 65 6e 0a")  # "caf\xE9 open", Latin-1
    one(latin1.txt encoding)
    # a stored zip that holds a .gz, another stored zip with a leak, and an address in its comment
    file(COPY "${SRC}/fixtures/nested.zip" DESTINATION "${WORK}/nested")
    scan("${WORK}/nested" ${NAMES})
    string(REGEX REPLACE "nested\\.zip:[0-9]+: personal" "nested.zip:N: personal" text "${text}")
    expect("a stored zip with parts inside" 7 "nested.zip!inner.zip!leak.txt:1: absolute_path"
           "nested.zip!logs/old.log.gz: not checked (compressed)" "nested.zip:N: personal")
    scan("${WORK}/nested" ${NAMES} --json)
    if(NOT rc STREQUAL "7" OR NOT text MATCHES "\"verdict\": *\"not_complete\""
       OR NOT text MATCHES "\"file\": *\"nested.zip!logs/old.log.gz\",[ \n]*\"reason\": *\"compressed\"")
        fail("the JSON report of a part not checked: exit ${rc}: ${text}")
    endif()
    # MIDI is on the list of what is read: a clean file is clean (leaks in one: mode length_bytes)
    write_hex("${WORK}/made" "4d 54 68 64 00 00 00 06 00 00 00 01 00 60 4d 54 72 6b 00 00 00 04 00 ff 2f 00")
    file(MAKE_DIRECTORY "${WORK}/midi")
    file(RENAME "${WORK}/made" "${WORK}/midi/song.mid")
    scan("${WORK}/midi" ${NAMES})
    expect("a clean MIDI file" 0)
elseif(MODE STREQUAL "paths")
    file(WRITE "${R}/hits.txt" [==[
cwd:/home/bob/x
PATH=/usr/bin:/home/bob
cc -I/home/bob/include a.c
cl -IC:/Users/bob/include a.c
open file:///C:/Users/bob/x
open file:///home/bob/x
open FILE://server/share/x
path=C%3A%5CUsers%5Cbob
see vscode://file/home/bob/x
{"text": "one\n/home/bob/x"}
https://example.org/open?path=/home/bob/x
\\wsl$\Ubuntu\home\bob
]==])
    set(want "")
    foreach(n RANGE 1 12)
        list(APPEND want "hits.txt:${n}: absolute_path")
    endforeach()
    scan("${R}" ${NAMES})
    expect("absolute paths" 5 ${want})
    file(WRITE "${WORK}/fine/fine.txt" [==[
see https://example.org/home/x and http://example.org:8080/Users/docs, then go on
docs/home/x ../home/x ./home/x run-3/home/x
a file:// URL names a file
]==])
    scan("${WORK}/fine" ${NAMES})
    expect("web URLs and relative paths" 0)
elseif(MODE STREQUAL "secrets")
    string(ASCII 195 171 E2)  # e with two dots, UTF-8
    file(WRITE "${WORK}/list.txt" "Zo${E2} Planted\n")
    set(lines [==[
{"text": "{\"password\": \"@P@\"}"}
{\"api_token\": \"@P@\"}
{'password': '@P@'}
&quot;client_secret&quot;: &quot;@P@&quot;
{"t": "{\"u\": \"{\\\"password\\\": \\\"@P@\\\"}\"}"}
{'request-id': 'abc-123'}
{"text": "{\"request_id\": \"abc-123\"}"}
{"name": "Zo\u00eb Planted"}
{"text": "one\nplantedacct"}
{"text": "{\"request_id\": null,\n\"token\": true}\n"}
see notes_plantedacct.txt and _plantedhost_
]==])
    string(REPLACE "@P@" "${PASS}" lines "${lines}")
    file(WRITE "${R}/chat.jsonl" "${lines}")
    scan("${R}" --personal "${WORK}/list.txt" ${NAMES})
    expect("escaped and quoted leaks" 5 "chat.jsonl:1: key" "chat.jsonl:2: key" "chat.jsonl:3: key" "chat.jsonl:4: key"
           "chat.jsonl:5: key" "chat.jsonl:6: request_id" "chat.jsonl:7: request_id" "chat.jsonl:8: personal" "chat.jsonl:9: personal"
           "chat.jsonl:11: personal")
elseif(MODE STREQUAL "names")
    file(WRITE "${R}/C--Users-plantedhost-x.txt" "a clean line\n")
    file(WRITE "${R}/notes_plantedacct.txt" "a clean line\n")
    file(WRITE "${R}/run-PlantedAcct-1/clean.txt" "a clean line\n")
    file(WRITE "${R}/run-PlantedAcct-1/leak.txt" "opened /home/someone/file\n")
    scan("${R}" ${NAMES})
    string(TOLOWER "${text}" lowered)
    if(lowered MATCHES "planted")
        fail("the report prints a name that holds a leak: ${text}")
    endif()
    # `[` and `]` would join list elements, so they are replaced before the lines are compared
    string(REGEX REPLACE "\\[hidden name ([0-9]+)\\]" "<hidden \\1>" text "${text}")
    expect("names" 5 "<hidden 1>:0: personal" "<hidden 2>:0: personal" "<hidden 3>:0: personal" "<hidden 3>/leak.txt:1: absolute_path")
    # the scanned folder's own name, one file alone, and a refusal below a hidden name
    file(WRITE "${WORK}/run plantedacct/clean.txt" "a clean line\n")
    scan("${WORK}/run plantedacct" ${NAMES})
    expect("the folder's own name" 5 ".:0: personal")
    scan("${WORK}/record/notes_plantedacct.txt" ${NAMES})
    string(REGEX REPLACE "\\[hidden name ([0-9]+)\\]" "<hidden \\1>" text "${text}")
    expect("one file" 5 "<hidden 1>:0: personal")
    file(MAKE_DIRECTORY "${WORK}/repo/of plantedacct/.git")
    scan("${WORK}/repo" ${NAMES} --json)
    if(NOT rc STREQUAL "7" OR NOT text MATCHES "evidence.record_scan.repository" OR text MATCHES "plantedacct")
        fail("a refusal below a hidden name: exit ${rc}: ${text}")
    endif()
elseif(MODE STREQUAL "links")
    file(WRITE "${WORK}/elsewhere/leak.txt" "opened /home/someone/file\n")
    file(WRITE "${R}/clean.txt" "a clean line\n")
    if(CMAKE_HOST_WIN32)  # a junction needs no special right
        file(TO_NATIVE_PATH "${R}/linked" link)
        file(TO_NATIVE_PATH "${WORK}/elsewhere" target)
        execute_process(COMMAND cmd /c mklink /J "${link}" "${target}" RESULT_VARIABLE lrc OUTPUT_QUIET ERROR_QUIET)
    else()
        file(CREATE_LINK "${WORK}/elsewhere" "${R}/linked" RESULT lrc SYMBOLIC)
    endif()
    if(NOT lrc STREQUAL "0" OR NOT EXISTS "${R}/linked/leak.txt")
        fail("the planted link could not be made: ${lrc}")
    endif()
    scan("${R}" ${NAMES})
    expect("a linked folder" 7 "linked: not checked (link)")
elseif(MODE STREQUAL "colours")
    string(ASCII 27 E)
    string(ASCII 8 B)
    string(ASCII 194 155 C1)  # the one-character form of ESC [
    set(BS "\\")
    file(WRITE "${R}/console.log" "${E}[36m/home/bob/x${E}[0m\n"
         "${E}[32mD:${BS}work${BS}x\n"
         "${E}[1;32mplantedacct${E}[0m\n"
         "${E}[33m${REQ}\n"
         "{\"text\": \"${BS}u001b[36m/home/bob/x\"}\n"
         "${BS}x1b[36m/home/bob/x\n"
         "/ho${E}[01;31m${E}[Kme/bob/x\n"
         "^[[36m/home/bob/x\n"
         "${BS}033[36m/home/bob/x\n"
         "${BS}e[36m/home/bob/x\n"
         "${E}]8;;file:///home/bob/x${E}${BS}here\n"
         "${E}[31mpassword${E}[0m=${PASS}\n"
         "p${B}pl${B}la${B}an${B}nt${B}te${B}ed${B}da${B}ac${B}cc${B}ct${B}t\n"
         "${C1}36m/home/bob/x\n"
         "${E}(B/home/bob/x\n"
         "${E}[32mok${E}[0m docs/home/x ${E}[1mdone${E}[0m\n")
    set(want "")
    foreach(n 1 2 5 6 7 8 9 10 11 14 15)
        list(APPEND want "console.log:${n}: absolute_path")
    endforeach()
    scan("${R}" ${NAMES})
    expect("terminal colours" 5 ${want} "console.log:3: personal" "console.log:4: request_id" "console.log:12: key" "console.log:13: personal")
elseif(MODE STREQUAL "length_bytes")
    # bytes as hex pairs: a number of 0..16383 as a MIDI length
    function(midi_length n var)
        math(EXPR low "${n} & 127" OUTPUT_FORMAT HEXADECIMAL)
        math(EXPR high "(${n} >> 7) | 128" OUTPUT_FORMAT HEXADECIMAL)
        string(REGEX REPLACE "^0x(.)$" "0x0\\1" low "${low}")
        string(SUBSTRING "${low}" 2 2 low)
        string(SUBSTRING "${high}" 2 2 high)
        if(n LESS 128)
            set(${var} "${low}" PARENT_SCOPE)
        else()
            set(${var} "${high} ${low}" PARENT_SCOPE)
        endif()
    endfunction()
    # a MIDI file with one event: `head` (ff 03, f0), the length and `text` made up to `size` bytes with x at its end or,
    # with FRONT, at its start; then the time `after` (one byte) and the end of the track
    function(write_midi path head text size where after)
        string(LENGTH "${text}" n)
        math(EXPR n "${size} - ${n}")
        string(REPEAT "x" ${n} pad)
        if(where STREQUAL "FRONT")
            string(PREPEND text "${pad} ")
            string(SUBSTRING "${text}" 1 -1 text)
        else()
            string(APPEND text "${pad}")
        endif()
        file(WRITE "${WORK}/part.txt" "${text}")
        file(READ "${WORK}/part.txt" hex HEX)
        string(REGEX REPLACE "(..)" "\\1 " hex "${hex}")
        midi_length(${size} len)
        set(events "00 ${head} ${len} ${hex}${after} ff 2f 00")
        string(REGEX MATCHALL "[0-9a-f][0-9a-f]" bytes "${events}")
        list(LENGTH bytes count)
        math(EXPR hi "256 + (${count} >> 8)" OUTPUT_FORMAT HEXADECIMAL)
        math(EXPR lo "256 + (${count} & 255)" OUTPUT_FORMAT HEXADECIMAL)
        string(SUBSTRING "${hi}" 3 2 hi)
        string(SUBSTRING "${lo}" 3 2 lo)
        write_hex("${path}" "4d 54 68 64 00 00 00 06 00 00 00 01 00 60 4d 54 72 6b 00 00 ${hi} ${lo} ${events}")
    endfunction()
    file(MAKE_DIRECTORY "${R}" "${WORK}/clean")
    write_midi("${R}/path70.mid" "ff 03" "D:/planted/song " 70 BACK 00)         # length byte F
    write_midi("${R}/path200.mid" "ff 01" "/home/planted/song " 200 BACK 00)    # length bytes 81 H
    write_midi("${R}/name100.mid" "ff 02" "plantedacct made this " 100 BACK 00)  # length byte d
    write_midi("${R}/id48.mid" "ff 01" "${REQ} " 48 BACK 00)                    # length byte 0
    write_midi("${R}/sysex71.mid" "f0" "/home/planted/song " 71 BACK 00)        # length byte G
    write_midi("${R}/end30.mid" "ff 01" " plantedacct" 30 FRONT 61)             # the next event's time is the letter a
    write_midi("${WORK}/clean/clean70.mid" "ff 03" "a clean track name " 70 BACK 00)
    # a WAV file whose comment field ends in the account name, directly before the letters IART of the next field
    file(WRITE "${WORK}/part.txt" "made on a quiet day by plantedacct")
    file(READ "${WORK}/part.txt" hex HEX)
    string(REGEX REPLACE "(..)" "\\1 " hex "${hex}")
    write_hex("${R}/field.wav" "52 49 46 46 44 00 00 00 57 41 56 45 4c 49 53 54 38 00 00 00 49 4e 46 4f 49 43 4d 54 22 00 00 00 ${hex}
        49 41 52 54 02 00 00 00 78 00")
    # an empty stored zip whose comment of 70 bytes starts with a path
    file(WRITE "${WORK}/part.txt" "D:/planted/bundle and more words, so that the comment has seventy byte")
    file(READ "${WORK}/part.txt" hex HEX)
    string(LENGTH "${hex}" n)
    if(NOT n EQUAL 140)
        fail("the planted zip comment has ${n} hex digits, not 140")
    endif()
    string(REGEX REPLACE "(..)" "\\1 " hex "${hex}")
    write_hex("${R}/comment.zip" "50 4b 05 06 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 46 00 ${hex}")
    # the same made up to 16710 bytes, so that both length bytes are letters: F and A
    string(REPEAT "78 " 16640 pad)
    write_hex("${R}/comment_long.zip" "50 4b 05 06 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 46 41 ${hex}${pad}")
    # a stored zip with one empty entry whose comment ends in the account name, directly before the letters PK; the names cut
    # out before the comment count as line ends
    file(WRITE "${WORK}/part.txt" "by plantedacct")
    file(READ "${WORK}/part.txt" hex HEX)
    string(REGEX REPLACE "(..)" "\\1 " hex "${hex}")
    set(zeros16 "00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00")
    write_hex("${R}/entry.zip" "50 4b 03 04 14 00 ${zeros16} 00 00 00 00 05 00 00 00 61 2e 74 78 74
        50 4b 01 02 14 00 14 00 ${zeros16} 00 00 00 00 05 00 00 00 0e 00 00 00 00 00 00 00 00 00 00 00 00 00 61 2e 74 78 74 ${hex}
        50 4b 05 06 00 00 00 00 01 00 01 00 41 00 00 00 23 00 00 00 00 00")
    scan("${R}" ${NAMES})
    expect("length bytes" 5 "entry.zip:3: personal" "path70.mid:1: absolute_path" "path200.mid:1: absolute_path" "name100.mid:1: personal" "id48.mid:1: request_id"
           "sysex71.mid:1: absolute_path" "end30.mid:1: personal" "field.wav:1: personal" "comment.zip:1: absolute_path"
           "comment_long.zip:1: absolute_path")
    scan("${WORK}/clean" ${NAMES})
    expect("a clean track name" 0)
elseif(MODE STREQUAL "accented")
    # the same letter written three ways: one sign, a letter and a separate accent, and the capital; then as one Latin-1 byte
    string(ASCII 195 169 ONE)
    string(ASCII 204 129 ACCENT)
    string(ASCII 195 137 CAPITAL)
    set(COMPOSED "plant${ONE}dacct")
    set(DECOMPOSED "plante${ACCENT}dacct")
    file(WRITE "${WORK}/composed/note.txt" "run by ${COMPOSED} today\n")
    file(WRITE "${WORK}/ascii_capitals/note.txt" "run by PLANT${ONE}DACCT today\n")
    file(WRITE "${WORK}/decomposed/note.txt" "run by ${DECOMPOSED} today\n")
    file(WRITE "${WORK}/capital/note.txt" "run by plant${CAPITAL}dacct today\n")
    file(WRITE "${WORK}/clean/note.txt" "run by nobody today\n")
    write_hex("${WORK}/latin.txt" "70 6c 61 6e 74 e9 64 61 63 63 74 0a")

    # the spelling given is found, for both options; capital and small a to z count as the same letter
    foreach(names IN ITEMS "--account;${COMPOSED};--computer;plantedhost" "--account;plantedacct;--computer;${COMPOSED}")
        foreach(dir composed ascii_capitals)
            scan("${WORK}/${dir}" ${names})
            expect("${names} in ${dir}" 5 "note.txt:1: personal")
        endforeach()
        scan("${WORK}/latin.txt" ${names})
        expect("${names} in Latin-1" 7 "latin.txt:1: personal" "latin.txt: not checked (encoding)")
        scan("${WORK}/clean" ${names})
        expect("${names} in a clean record" 0)
    endforeach()
    scan("${WORK}/decomposed" --account "${DECOMPOSED}" --computer plantedhost)
    expect("a separate accent, given the same way" 5 "note.txt:1: personal")

    # the other spellings are not found by the name alone (contracts/record-scan.md, known limits) ...
    scan("${WORK}/decomposed" --account "${COMPOSED}" --computer plantedhost)
    expect("a separate accent, given as one sign" 0)
    scan("${WORK}/composed" --account "${DECOMPOSED}" --computer plantedhost)
    expect("one sign, given as a separate accent" 0)
    scan("${WORK}/capital" --account "${COMPOSED}" --computer plantedhost)
    expect("the accented letter as a capital" 0)
    # ... but by the personal list, here in a folder and a file with accents in their names
    set(LIST "${WORK}/liste ${ONE}/noms ${ONE}.txt")
    file(WRITE "${LIST}" "${DECOMPOSED}\nplant${CAPITAL}dacct\n")
    foreach(dir decomposed capital)
        scan("${WORK}/${dir}" --account "${COMPOSED}" --computer plantedhost --personal "${LIST}")
        expect("${dir} by the personal list" 5 "note.txt:1: personal")
    endforeach()
    file(WRITE "${WORK}/dossier ${ONE}/note.txt" "opened /home/someone/file\n")
    scan("${WORK}/dossier ${ONE}" ${NAMES})
    expect("a record folder with an accent" 5 "note.txt:1: absolute_path")

    # A name that is no readable text would never be found: refused, never "checked". The sign U+FFFD (239 191 189) is
    # what Windows hands over for a letter it could not read; elsewhere a single byte 233, which is no UTF-8, arrives as it
    # is (CMake on Windows does not start a program with it).
    string(ASCII 239 191 189 LOST)
    set(unreadable "plant${LOST}dacct")
    if(NOT CMAKE_HOST_WIN32)
        string(ASCII 233 BYTE)
        list(APPEND unreadable "plant${BYTE}dacct")
    endif()
    foreach(bad IN LISTS unreadable)
        foreach(names IN ITEMS "--account;${bad};--computer;plantedhost" "--account;plantedacct;--computer;${bad}")
            scan("${WORK}/clean" ${names} --json)
            if(NOT rc STREQUAL "7" OR NOT text MATCHES "\"evidence.record_scan.name\"" OR text MATCHES "checked|clean|dacct")
                fail("a name that is no text (${names}): exit ${rc}, want 7 with evidence.record_scan.name: ${text}")
            endif()
        endforeach()
    endforeach()
    # the same when the system supplies the name
    foreach(var USERNAME COMPUTERNAME)
        set(before "$ENV{${var}}")
        set(ENV{${var}} "plant${LOST}dacct")
        scan("${WORK}/clean" --json)
        set(ENV{${var}} "${before}")
        if(NOT rc STREQUAL "7" OR NOT text MATCHES "\"evidence.record_scan.name\"" OR text MATCHES "dacct")
            fail("${var} is no text: exit ${rc}, want 7 with evidence.record_scan.name: ${text}")
        endif()
    endforeach()

    # role-passk opens its --records path as it is given: with accents it reads the same file as without
    file(WRITE "${WORK}/plain.jsonl" "{\"schema\": \"mg.role_passk.record/1\", \"role\": \"bass\", \"brief\": \"b1\", \"seed\": 1, \"repeat\": 1, \"proposals\": 2, \"rejected\": 1, \"success\": true}\n")
    file(COPY_FILE "${WORK}/plain.jsonl" "${WORK}/essai ${ONE}.jsonl")
    foreach(name "plain" "essai ${ONE}")
        execute_process(COMMAND "${EXE}" role-passk --records "${WORK}/${name}.jsonl" --k 1 --json
                        RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 120)
        if(NOT rc STREQUAL "0" OR NOT o MATCHES "bass")
            fail("role-passk --records with '${name}': exit ${rc}: ${o}${e}")
        endif()
    endforeach()
    # the program itself in a folder with an accent in its name
    file(COPY "${EXE}" DESTINATION "${WORK}/outil ${ONE}")
    cmake_path(GET EXE FILENAME exe)
    execute_process(COMMAND "${WORK}/outil ${ONE}/${exe}" --version RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 120)
    if(NOT rc STREQUAL "0")
        fail("started from a folder with an accent: exit ${rc}: ${o}${e}")
    endif()
else()
    message(FATAL_ERROR "unknown MODE ${MODE}")
endif()

if(failures)
    list(JOIN failures "\n  " msg)
    message(FATAL_ERROR "record scan ${MODE}: FAILED\n  ${msg}")
endif()
if(skipped)  # printed only when every check that did run has passed
    list(JOIN skipped " and " msg)
    message("SKIPPED: ${msg} could still be read after the right to read was taken away (this user is root or an administrator)")
endif()
message(STATUS "record scan ${MODE}: OK")
