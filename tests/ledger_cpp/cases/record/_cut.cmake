# Shared setup of cases 17-20 (not a case): the real ledger cut to the 643 records before Round 6, without the
# `round6` block and the Round 6 amendments, `current` inside the cut (the shape `extend --round 6` started from).
# MAC-TT-2 (gate time): removing one record per string(JSON REMOVE) re-read and re-wrote the whole ledger text 226
# times per case, four times over. Now the `features` array is taken once, the records after the 643rd are dropped from
# its text (each top-level element of the array as CMake writes it starts with a newline, two spaces and "{"; a JSON
# string holds no raw newline and a nested object is indented deeper) and the array is set back once. CMake writes the
# same value the same way, so the cut text is byte-identical to the old loop's (checked on the pinned ledger); if the
# array text ever lacks that separator, the old loop runs. The four cases cut the same input, so the first result is
# kept for the others (a global property keyed by the input's SHA-256, one ledger_cases.cmake process).
string(SHA256 _cut_key "${doc}")
get_property(_cut_have GLOBAL PROPERTY "MG_LEDGER_CUT_${_cut_key}" SET)
if(_cut_have)
    get_property(doc GLOBAL PROPERTY "MG_LEDGER_CUT_${_cut_key}")
else()
    string(JSON _n LENGTH "${doc}" features)
    string(JSON _f GET "${doc}" features)
    set(_cut_fast ON)
    while(_n GREATER 643)
        math(EXPR _n "${_n} - 1")
        string(FIND "${_f}" "\n  {" _p REVERSE)
        if(_p LESS 1)
            set(_cut_fast OFF)
            break()
        endif()
        string(SUBSTRING "${_f}" 0 ${_p} _f)
    endwhile()
    if(_cut_fast)
        string(REGEX REPLACE ",$" "" _f "${_f}")
        string(APPEND _f "\n]")
        string(JSON doc SET "${doc}" features "${_f}")
    else()
        string(JSON _n LENGTH "${doc}" features)
        while(_n GREATER 643)
            math(EXPR _n "${_n} - 1")
            string(JSON doc REMOVE "${doc}" features ${_n})
        endwhile()
    endif()
    string(JSON doc REMOVE "${doc}" round6)
    string(JSON doc REMOVE "${doc}" round6_amendments)
    string(JSON doc SET "${doc}" current [["MG-643"]])
    set_property(GLOBAL PROPERTY "MG_LEDGER_CUT_${_cut_key}" "${doc}")
endif()
