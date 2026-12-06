# Shared helpers of the MG-870 cases (not a case: the registrations glob [0-9]*.cmake). The extend and amendment cases
# replace the in-process checks of the deleted Python harnesses tests/scripts/test_ledger_extend*.py and
# test_round6_amend_sequence.py with mg_ledger runs on cut copies of the ledger.

# mg870_cut(<keep>): keep the first <keep> records of `doc` (the ledger text in its writer form) and drop the rest by
# text, which is much faster than one string(JSON REMOVE) per record on the multi-megabyte ledger.
macro(mg870_cut keep)
    math(EXPR _mg870_next "${keep} + 1")
    string(FIND "${doc}" "\"id\": \"MG-${_mg870_next}\"" _mg870_p)
    if(_mg870_p EQUAL -1)
        message(FATAL_ERROR "_mg870.cmake: MG-${_mg870_next} not in the ledger")
    endif()
    string(SUBSTRING "${doc}" 0 ${_mg870_p} _mg870_head)
    string(FIND "${_mg870_head}" "{" _mg870_s REVERSE)
    string(SUBSTRING "${doc}" 0 ${_mg870_s} _mg870_head)
    string(FIND "${_mg870_head}" "," _mg870_c REVERSE)
    string(FIND "${doc}" "\n  \"updated_utc\"" _mg870_u)
    set(_mg870_eol "\n")
    string(FIND "${doc}" "\r\n" _mg870_cr)
    if(NOT _mg870_cr EQUAL -1)
        set(_mg870_eol "\r\n")
    endif()
    string(SUBSTRING "${doc}" 0 ${_mg870_c} _mg870_a)
    math(EXPR _mg870_u "${_mg870_u} + 1")
    string(SUBSTRING "${doc}" ${_mg870_u} -1 _mg870_b)
    set(doc "${_mg870_a}${_mg870_eol}  ],${_mg870_eol}${_mg870_b}")
    string(JSON _mg870_n LENGTH "${doc}" features)
    if(NOT _mg870_n EQUAL ${keep})
        message(FATAL_ERROR "_mg870.cmake: the cut left ${_mg870_n} records, expected ${keep}")
    endif()
endmacro()

# mg870_drop(<key>...): remove top-level keys that exist.
macro(mg870_drop)
    foreach(_mg870_k ${ARGN})
        string(JSON _mg870_t ERROR_VARIABLE _mg870_e TYPE "${doc}" ${_mg870_k})
        if(_mg870_e STREQUAL "NOTFOUND")
            string(JSON doc REMOVE "${doc}" ${_mg870_k})
        endif()
    endforeach()
endmacro()

# The ledger before Round 4 (MG-582: 581 records, no round4/5/6 blocks, `current` inside the cut), before Round 5
# (MG-612: 611 records) and before the cpptools amendment (835 records, only the rp178 amendment declared).
macro(mg870_pre_round4)
    mg870_cut(581)
    mg870_drop(round4 round5 round6 round6_amendments)
    string(JSON doc SET "${doc}" current [["MG-301"]])
endmacro()
macro(mg870_pre_round5)
    mg870_cut(611)
    mg870_drop(round5 round6 round6_amendments)
    string(JSON doc SET "${doc}" current [["MG-301"]])
endmacro()
macro(mg870_pre_cpptools)
    mg870_cut(835)
    string(JSON _mg870_na LENGTH "${doc}" round6_amendments)
    while(_mg870_na GREATER 1)
        math(EXPR _mg870_na "${_mg870_na} - 1")
        string(JSON doc REMOVE "${doc}" round6_amendments ${_mg870_na})
    endwhile()
endmacro()

# A tracked file inside the repository for `real --evidence` (the command stores its repository-relative path and
# SHA-256): the gate manifest fixture of MG-828 (local evidence under .autonomy/evidence is gitignored since the
# 2026-12-05 history rewrite, so it is not present in every checkout).
set(MG870_EVIDENCE "${REPO}/tests/ledger_cpp/fixtures/gate-manifest-MG-828.json")
