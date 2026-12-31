cmake_minimum_required(VERSION 3.25)
# backlog.cap_0038.ac01_scan_record_before_leaving_private_r (MG-1324): `mg_evidence record-scan` finds keys, request ids,
# absolute paths and personal strings in a record before it leaves the private repository, names only the file, line and
# kind, never the matched text, and changes nothing. Planted files only; every key-like value is assembled at run time so
# no checked-in file holds one. No provider, CLI or network.
#   cmake -DEXE=<mg_evidence> -DWORK=<dir> -DSRC=<this folder> -P record_scan.cmake
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(failures "")
set(NAMES --account plantedacct --computer plantedhost)

function(scan)
    execute_process(COMMAND "${EXE}" record-scan ${ARGN} RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e
                    WORKING_DIRECTORY "${WORK}" TIMEOUT 120)
    string(REPLACE "\r" "" t "${o}${e}")
    set(rc "${rc}" PARENT_SCOPE)
    set(text "${t}" PARENT_SCOPE)
endfunction()
macro(fail msg)
    list(APPEND failures "${msg}")
endmacro()

# Planted secrets, assembled here (never stored in a file of the repository).
string(CONCAT KEY "sk-" "ant-" "api03-" "PLANTEDkeyVALUE0123456789abcdefXYZ")
string(CONCAT PASS "hunter" "2hunter" "2planted")
set(REQ "req_ABCDEFGHIJKLMNOPQRSTUVWX")
set(MAIL "someone.planted@example.org")
set(LISTED "ListEntryOne")
set(SECRETS "${KEY}" "${PASS}" "${REQ}" "${MAIL}" "${LISTED}" plantedacct plantedhost "C:/Users/planted")

# The record: one clean file, one file per kind, digests and URLs that are no leak, a nested leak and a stored zip.
set(R "${WORK}/record")
file(WRITE "${R}/clean.txt" "a clean line\nanother clean line\n")
file(WRITE "${R}/key.txt" "notes\ntoken: ${KEY}\n{\"password\": \"${PASS}\"}\n")
file(WRITE "${R}/reqid.txt" "id ${REQ}\n")
file(WRITE "${R}/path.txt" "saved to C:/Users/planted/x\n")
file(WRITE "${R}/mail.txt" "write to ${MAIL}\n${LISTED} was here\nWrite to ${MAIL}.\nask ${MAIL}... thanks\nor ${MAIL}- soon\nno address: a@b. and c@.org.\n")
file(WRITE "${R}/acct.txt" "made by plantedacct today\nbuilt on PLANTEDHOST\n")
string(REPEAT "ab12" 16 HEX64)
string(REPEAT "cd34" 10 HEX40)
file(WRITE "${R}/hashes.txt" "sha256 ${HEX64}\n{\"api_key\": \"${HEX40}\"}\n{\"auth_token\": true}\n")
file(WRITE "${R}/urls.txt" "see https://example.org/Users/docs and http://example.org/home/x\n")
file(WRITE "${R}/nested/deep/leak.txt" "first\nsecond\nopened /home/someone/file\n")
file(COPY "${SRC}/fixtures/stored.zip" DESTINATION "${R}")
file(WRITE "${WORK}/personal.txt" "# planted personal list\n\n${LISTED}\n")
file(GLOB_RECURSE planted RELATIVE "${R}" "${R}/*")
list(SORT planted)
set(before "")
foreach(f IN LISTS planted)
    file(SHA256 "${R}/${f}" h)
    list(APPEND before "${f}=${h}")
endforeach()

set(EXPECTED
    "acct.txt:1: personal"
    "acct.txt:2: personal"
    "key.txt:2: key"
    "key.txt:3: key"
    "mail.txt:1: personal"
    "mail.txt:2: personal"
    "mail.txt:3: personal"
    "mail.txt:4: personal"
    "mail.txt:5: personal"
    "nested/deep/leak.txt:3: absolute_path"
    "path.txt:1: absolute_path"
    "reqid.txt:1: request_id"
    "stored.zip!cells/c1.json:2: request_id"
    "stored.zip!cells/c1.json:3: absolute_path")

# Compares the hit lines of `out` with `want`; sets `bad` to the first difference (empty when equal).
function(check_hits out want)
    string(REGEX MATCHALL "[^\n]*: (key|request_id|absolute_path|personal)\n" lines "${out}")
    set(got "")
    foreach(l IN LISTS lines)
        string(STRIP "${l}" l)
        list(APPEND got "${l}")
    endforeach()
    if(NOT got STREQUAL want)
        set(bad "hits differ: got [${got}] want [${want}]" PARENT_SCOPE)
    else()
        set(bad "" PARENT_SCOPE)
    endif()
endfunction()
function(check_quiet out)
    set(leak "")
    foreach(s IN LISTS SECRETS)
        string(FIND "${out}" "${s}" at)
        if(NOT at EQUAL -1)
            set(leak "the output holds a planted string")
        endif()
    endforeach()
    set(leak "${leak}" PARENT_SCOPE)
endfunction()

# 1: hits, text output: exit 5, every line, the summary, no planted string.
scan("${R}" --personal "${WORK}/personal.txt" ${NAMES})
check_hits("${text}" "${EXPECTED}")
check_quiet("${text}")
if(NOT rc STREQUAL "5" OR bad OR leak OR NOT text MATCHES "record scan: 11 files, 14 hits \\(key 2, request_id 2, absolute_path 3, personal 7\\)")
    fail("text scan: exit ${rc} ${bad} ${leak}: ${text}")
endif()

# 2: the same with --json: exit 5, the result object, no planted string.
scan("${R}" --personal "${WORK}/personal.txt" ${NAMES} --json)
check_quiet("${text}")
if(NOT rc STREQUAL "5" OR leak OR NOT text MATCHES "\"schema\": *\"mg.evidence.record_scan/1\"" OR NOT text MATCHES "\"hits\": *14"
   OR NOT text MATCHES "\"account_name\": *\"checked\"" OR NOT text MATCHES "\"personal_list\": *1"
   OR NOT text MATCHES "\"file\": *\"stored.zip!cells/c1.json\",[ \n]*\"kind\": *\"absolute_path\",[ \n]*\"line\": *3")
    fail("json scan: exit ${rc} ${leak}: ${text}")
endif()

# 3: nothing changed in the record.
set(after "")
foreach(f IN LISTS planted)
    file(SHA256 "${R}/${f}" h)
    list(APPEND after "${f}=${h}")
endforeach()
if(NOT before STREQUAL after)
    fail("the record changed")
endif()

# 4: a clean record: exit 0 and the clean summary.
file(MAKE_DIRECTORY "${WORK}/clean")
file(COPY "${R}/clean.txt" "${R}/hashes.txt" "${R}/urls.txt" DESTINATION "${WORK}/clean")
scan("${WORK}/clean" ${NAMES})
if(NOT rc STREQUAL "0" OR NOT text MATCHES "record scan: 3 files, 0 hits \\(account name checked, computer name checked, personal list 0\\)")
    fail("clean: exit ${rc}: ${text}")
endif()

# 5: not checked and refused (--json, so the reason or code is printed; not_clean.cmake has more). A deflated zip, a .git folder, an empty folder, a missing record, a missing list, short and empty names.
file(MAKE_DIRECTORY "${WORK}/zsrc")
file(WRITE "${WORK}/zsrc/a.txt" "plain text that is deflated by the archive writer, plain text, plain text, plain text\n")
file(MAKE_DIRECTORY "${WORK}/deflated")
file(ARCHIVE_CREATE OUTPUT "${WORK}/deflated/d.zip" PATHS "${WORK}/zsrc/a.txt" FORMAT zip)
scan("${WORK}/deflated" ${NAMES} --json)
if(NOT rc STREQUAL "7" OR NOT text MATCHES "\"file\": *\"d.zip\",[ \n]*\"reason\": *\"compressed\"")
    fail("deflated zip: exit ${rc}: ${text}")
endif()
file(MAKE_DIRECTORY "${WORK}/repo/.git")
file(WRITE "${WORK}/repo/a.txt" "x\n")
scan("${WORK}/repo" ${NAMES} --json)
if(NOT rc STREQUAL "7" OR NOT text MATCHES "evidence.record_scan.repository")
    fail("repository: exit ${rc}: ${text}")
endif()
file(MAKE_DIRECTORY "${WORK}/empty")
scan("${WORK}/empty" ${NAMES} --json)
if(NOT rc STREQUAL "7" OR NOT text MATCHES "evidence.record_scan.input")
    fail("empty folder: exit ${rc}: ${text}")
endif()
scan("${WORK}/missing" ${NAMES} --json)
if(NOT rc STREQUAL "7" OR NOT text MATCHES "evidence.record_scan.input")
    fail("missing record: exit ${rc}: ${text}")
endif()
scan("${R}" --personal "${WORK}/no-list.txt" ${NAMES} --json)
if(NOT rc STREQUAL "7" OR NOT text MATCHES "evidence.record_scan.input")
    fail("missing list: exit ${rc}: ${text}")
endif()
file(WRITE "${WORK}/short.txt" "ab\n")
scan("${R}" --personal "${WORK}/short.txt" ${NAMES})
if(NOT rc STREQUAL "2")
    fail("short list entry: exit ${rc}: ${text}")
endif()
scan("${R}" --account= --computer plantedhost)
if(NOT rc STREQUAL "2")
    fail("empty account: exit ${rc}: ${text}")
endif()

# 6: planted fault: the hits of a keys-only scan fail the same comparison (3 of 4 kinds missing).
set(KEYS_ONLY "key.txt:2: key" "key.txt:3: key")
set(fake "")
foreach(l IN LISTS KEYS_ONLY)
    string(APPEND fake "${l}\n")
endforeach()
check_hits("${fake}" "${EXPECTED}")
if(NOT bad)
    fail("planted fault: a keys-only result passed the comparison")
endif()

if(failures)
    list(JOIN failures "\n  " msg)
    message(FATAL_ERROR "record scan: FAILED\n  ${msg}")
endif()
message(STATUS "record scan: OK")
