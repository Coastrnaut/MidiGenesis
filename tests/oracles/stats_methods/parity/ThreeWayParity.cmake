# governance.r6_stats_parity_native (MG-1048, R8F33-AC06), CMake script mode, judged by exit code:
#   cmake -DSTUDIO=<midigenesis_studio_core> -DORACLE=<mg_oracle_stats_methods> -DROOT=<source root> -DWORK=<dir>
#         [-DPYTHON=<python>] [-DEVIDENCE=<dir for parity-<group>.log and mutation-<group>.log>] -P ThreeWayParity.cmake
# Three legs on every entry of parity/cases.json (the MG-721 reference cases of the 13 oracle methods with a reference
# file, R7 captures and test_stats_parity synthetic cases):
#   product: `midigenesis_studio_core studio stats <command> --params <json> --json` (the call surface of
#            tests/r6/runner/test_stats_parity.py; FR-013);
#   python:  stats.py through that test's own <group>_expected(params) builders, only on the pinned CPython
#            (tests/r6/stats/r7/pins/crt.json "python"); otherwise reported Not Run, never passed;
#   native:  mg_oracle_stats_methods --parity on the rows written here.
# One planted product value per group (cases.json "planted", changed in this driver's copy only) must be flagged by
# product-vs-native and, when the Python leg ran, by product-vs-Python. Coverage report (FR-009): every function name
# declared at column 0 of include/midigenesis/analysis/experiment_stats.h and paired_stats.h must appear in the
# PROTOCOL.md tables (covered by an oracle method or listed with a reason); the 7 MG-721 ids not in the oracle are
# printed with research's ruling.
cmake_minimum_required(VERSION 3.25)
foreach(v STUDIO ORACLE ROOT WORK)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "usage: cmake -DSTUDIO=<exe> -DORACLE=<exe> -DROOT=<dir> -DWORK=<dir> [-DPYTHON=<exe>] -P ThreeWayParity.cmake")
    endif()
endforeach()
set(HERE "${CMAKE_CURRENT_LIST_DIR}")
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}")
set(failures "")
file(READ "${HERE}/cases.json" doc)
string(JSON nentries LENGTH "${doc}" entries)
math(EXPR last "${nentries} - 1")

# ---- product leg
set(product_failed 0)
foreach(i RANGE ${last})
    string(JSON cmd GET "${doc}" entries ${i} command)
    string(JSON params GET "${doc}" entries ${i} params)
    string(JSON ename GET "${doc}" entries ${i} name)
    execute_process(COMMAND "${CMAKE_COMMAND}" -E env QT_QPA_PLATFORM=offscreen "${STUDIO}" studio stats ${cmd}
        --params "${params}" --json RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 240)
    string(JSON res ERROR_VARIABLE jerr GET "${o}" result)
    if(NOT rc STREQUAL "0" OR jerr)
        set(res "null")
        math(EXPR product_failed "${product_failed} + 1")
        list(APPEND failures "product leg ${ename}: exit ${rc} ${e}")
    endif()
    set(product_${i} "${res}")
endforeach()

# ---- Python leg (pinned CPython only)
file(READ "${ROOT}/tests/r6/stats/r7/pins/crt.json" crt)
string(JSON pinned GET "${crt}" python)
set(python_run OFF)
set(python_note "Not Run (no Python interpreter given)")
if(DEFINED PYTHON AND NOT PYTHON STREQUAL "")
    execute_process(COMMAND "${PYTHON}" -I -c "import platform; print(platform.python_version())"
        RESULT_VARIABLE rc OUTPUT_VARIABLE pyver TIMEOUT 60)
    string(STRIP "${pyver}" pyver)
    if(rc STREQUAL "0" AND pyver STREQUAL pinned)
        set(python_run ON)
    else()
        set(python_note "Not Run (CPython ${pyver}, pinned ${pinned})")
    endif()
endif()
if(python_run)
    set(items "")
    foreach(i RANGE ${last})
        string(JSON g GET "${doc}" entries ${i} group)
        string(JSON params GET "${doc}" entries ${i} params)
        list(APPEND items "[\"${g}\", ${params}]")
    endforeach()
    string(JOIN ",\n" items ${items})
    file(WRITE "${WORK}/python_in.json" "[${items}]\n")
    set(code [=[
import json, sys
sys.path.insert(0, sys.argv[1])
import test_stats_parity as T
out = []
for group, params in json.load(open(sys.argv[2], encoding="utf-8")):
    try:
        out.append(T.clean(getattr(T, group + "_expected")(params)))
    except Exception as exc:
        out.append({"python_error": repr(exc)})
json.dump(out, open(sys.argv[3], "w", encoding="utf-8"), allow_nan=False)
]=])
    execute_process(COMMAND "${PYTHON}" -I -c "${code}" "${ROOT}/tests/r6/runner" "${WORK}/python_in.json"
        "${WORK}/python_out.json" RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 600)
    if(NOT rc STREQUAL "0")
        list(APPEND failures "python leg: exit ${rc} ${o}${e}")
        set(python_run OFF)
        set(python_note "failed")
    else()
        file(READ "${WORK}/python_out.json" pyout)
        set(python_note "run (CPython ${pyver})")
    endif()
endif()

# ---- known divergences (parity/divergences.json, FR-018): row name -> {"field": "id", ...}
file(READ "${HERE}/divergences.json" divdoc)
string(JSON ndiv LENGTH "${divdoc}" divergences)
math(EXPR dlast "${ndiv} - 1")
function(known_for row_name out)
    set(obj "{}")
    foreach(d RANGE ${dlast})
        string(JSON drow GET "${divdoc}" divergences ${d} row)
        if(drow STREQUAL row_name)
            string(JSON did GET "${divdoc}" divergences ${d} id)
            string(JSON dfield GET "${divdoc}" divergences ${d} field)
            string(JSON obj SET "${obj}" "${dfield}" "\"${did}\"")
        endif()
    endforeach()
    set(${out} "${obj}" PARENT_SCOPE)
endfunction()

# ---- rows for the native comparison
set(rows "")
set(nrows 0)
foreach(i RANGE ${last})
    string(JSON g GET "${doc}" entries ${i} group)
    string(JSON nr LENGTH "${doc}" entries ${i} rows)
    set(py "null")
    if(python_run)
        string(JSON py GET "${pyout}" ${i})
    endif()
    math(EXPR rlast "${nr} - 1")
    foreach(r RANGE ${rlast})
        string(JSON m GET "${doc}" entries ${i} rows ${r} method)
        string(JSON rn GET "${doc}" entries ${i} rows ${r} name)
        string(JSON args GET "${doc}" entries ${i} rows ${r} args)
        string(JSON fields GET "${doc}" entries ${i} rows ${r} fields)
        known_for("${rn}" known)
        list(APPEND rows "{\"group\": \"${g}\", \"method\": \"${m}\", \"name\": \"${rn}\", \"args\": ${args}, \"fields\": ${fields}, \"product\": ${product_${i}}, \"python\": ${py}, \"known\": ${known}}")
        math(EXPR nrows "${nrows} + 1")
    endforeach()
endforeach()

# ---- planted product values (driver copy only)
string(JSON nplant LENGTH "${doc}" planted)
math(EXPR plast "${nplant} - 1")
foreach(p RANGE ${plast})
    string(JSON pg GET "${doc}" planted ${p} group)
    string(JSON pentry GET "${doc}" planted ${p} entry)
    string(JSON ppath GET "${doc}" planted ${p} path)
    string(JSON pvalue GET "${doc}" planted ${p} value)
    set(found -1)
    foreach(i RANGE ${last})
        string(JSON en GET "${doc}" entries ${i} name)
        if(en STREQUAL pentry)
            set(found ${i})
        endif()
    endforeach()
    if(found EQUAL -1 OR product_${found} STREQUAL "null")
        list(APPEND failures "planted ${pg}: entry ${pentry} has no product result")
        continue()
    endif()
    string(REPLACE "/" ";" keys "${ppath}")
    string(JSON planted_product SET "${product_${found}}" ${keys} "${pvalue}")
    set(py "null")
    if(python_run)
        string(JSON py GET "${pyout}" ${found})
    endif()
    string(JSON nr LENGTH "${doc}" entries ${found} rows)
    math(EXPR rlast "${nr} - 1")
    set(phits 0)
    foreach(r RANGE ${rlast})
        string(JSON fields GET "${doc}" entries ${found} rows ${r} fields)
        string(REGEX REPLACE "/[0-9]+(/|$)" "/*\\1" pattern "${ppath}")
        string(FIND "${fields}" "\"${pattern}\"" hit)
        string(FIND "${fields}" "\"${ppath}\"" literal_hit)  # MG-1083j: field paths with a fixed index
        if(hit EQUAL -1 AND literal_hit EQUAL -1)
            continue()
        endif()
        math(EXPR phits "${phits} + 1")
        string(JSON m GET "${doc}" entries ${found} rows ${r} method)
        string(JSON rn GET "${doc}" entries ${found} rows ${r} name)
        string(JSON args GET "${doc}" entries ${found} rows ${r} args)
        list(APPEND rows "{\"group\": \"${pg}\", \"method\": \"${m}\", \"name\": \"${rn}\", \"args\": ${args}, \"fields\": ${fields}, \"product\": ${planted_product}, \"python\": ${py}, \"planted\": true}")
    endforeach()
    # MG-1083j: a planted path that reaches no row would otherwise be skipped without a word; fail instead.
    if(phits EQUAL 0)
        list(APPEND failures "planted ${pg}: path ${ppath} of entry ${pentry} matches no row field path")
    endif()
endforeach()
string(JOIN ",\n" rows ${rows})
file(WRITE "${WORK}/rows.json" "{\"rows\": [\n${rows}\n]}\n")
execute_process(COMMAND "${ORACLE}" --parity "${WORK}/rows.json" RESULT_VARIABLE rc OUTPUT_VARIABLE o ERROR_VARIABLE e TIMEOUT 600)
message("${o}${e}")
if(NOT rc STREQUAL "0")
    list(APPEND failures "native comparison: exit ${rc} (see DISAGREE / MISSED lines above)")
endif()
string(REGEX MATCH "oracle stats parity: [^\n]*" summary "${o}")

# ---- evidence logs per group
if(DEFINED EVIDENCE AND NOT EVIDENCE STREQUAL "")
    file(MAKE_DIRECTORY "${EVIDENCE}")
    string(REPLACE "\n" ";" lines "${o}")
    foreach(g paired proportion adjust bootstrap association power)
        set(plog "python leg: ${python_note}\n")
        set(mlog "")
        foreach(line IN LISTS lines)
            if(line MATCHES "^row ${g}/" OR line MATCHES "^parity group ${g}:")
                if(line MATCHES "\\(planted\\)")
                    string(APPEND mlog "${line}\n")
                else()
                    string(APPEND plog "${line}\n")
                endif()
            elseif(line MATCHES "^planted ${g}/")
                string(APPEND mlog "${line}\n")
            endif()
        endforeach()
        file(WRITE "${EVIDENCE}/parity-${g}.log" "${plog}")
        file(WRITE "${EVIDENCE}/mutation-${g}.log" "${mlog}")
    endforeach()
endif()

# ---- coverage (FR-009)
file(READ "${ROOT}/tests/oracles/stats_methods/PROTOCOL.md" protocol)
set(uncovered "")
set(ndecl 0)
foreach(h experiment_stats.h paired_stats.h)
    file(STRINGS "${ROOT}/include/midigenesis/analysis/${h}" decls REGEX "^[A-Za-z][^;{}()]*[ *&]([A-Za-z_][A-Za-z0-9_]*)\\(")
    foreach(d IN LISTS decls)
        if(d MATCHES "^(struct|class|using|namespace|typedef|enum|template|#|//|return)")
            continue()
        endif()
        string(REGEX MATCH "([A-Za-z_][A-Za-z0-9_]*)\\(" fn "${d}")
        set(fn "${CMAKE_MATCH_1}")
        if(fn STREQUAL "" OR fn STREQUAL "operator")
            continue()
        endif()
        math(EXPR ndecl "${ndecl} + 1")
        if(NOT protocol MATCHES "[^A-Za-z0-9_]${fn}[^A-Za-z0-9_]")
            list(APPEND uncovered "${h}:${fn}")
        endif()
    endforeach()
endforeach()
list(REMOVE_DUPLICATES uncovered)
if(uncovered)
    string(REPLACE ";" ", " u "${uncovered}")
    list(APPEND failures "coverage: declared product functions missing from PROTOCOL.md 'Not in the oracle': ${u}")
endif()
message("coverage: ${ndecl} declarations of experiment_stats.h and paired_stats.h, each listed in PROTOCOL.md (covered or with a reason)")
foreach(row IN ITEMS
        "cluster_mean_t|covered since MG-1083j (oracle method cluster_mean_t)"
        "spearman|covered since MG-1083j (oracle method spearman)"
        "mann_whitney_auc|covered since MG-1083j (oracle method mann_whitney_auc)"
        "cohen_kappa|covered since MG-1083j (oracle method cohen_kappa)"
        "tost|research ruling: Round 8 follow-up after MG-1048, oracle before first primary use"
        "permutation_test|exact branch covered since MG-1083k (oracle method permutation_test_exact); the sampled branch above 16 non-zero differences is not compared (no exported draws, research R10)"
        "kendall_tau_b|research ruling: no oracle")
    string(REPLACE "|" ";" row "${row}")
    list(GET row 0 id)
    list(GET row 1 why)
    message("not in the oracle: MG-721 ${id}: ${why}")
endforeach()
message("not compared: bca_ci (the product exports no resample indices, research R10; product finding: the product falls back only below 2 units, the oracle below 20 non-zero differences, FR-015); percentile and cluster bootstrap bounds (same reason; the estimate is compared, the bounds are checked by oracle.stats_methods_contract and oracle.stats_bootstrap_mc); hodges_lehmann_ci (no product counterpart: hlExactInterval is the exact interval)")

# Runtime pins (tests/r6/stats/r7/pins): each file covered or excluded with its reason (MG-1048 T018). A pin file
# added later and not listed here fails the run.
set(pin_reasons
    "crt.json|used: the pinned CPython version decides whether the Python leg runs"
    "draw_order.json|excluded: pins the product's own resample draw order, the oracle never reproduces the product generator (exact mode needs exported indices, research R10)"
    "math.json|excluded: pins the product's portable math functions, not an oracle method result"
    "multiverse.json|excluded: multiverse rows (bootstrap intervals on the product's draws), no exported indices"
    "multiverse_decisions.json|excluded: multiverse decision shares, not an oracle method"
    "power.json|excluded: pins the product's Monte Carlo power and search helpers; the exact McNemar power and the half-widths are compared by value through power rows (MG-1083k), not through this pin"
    "repr.json|excluded: number formatting, not statistics"
    "rng.json|excluded: the product generator streams, the oracle uses its own PCG32"
    "sum.json|excluded: summation order pins of the product port, not an oracle method")
get_filename_component(ROOT "${ROOT}" ABSOLUTE)
file(GLOB pin_files RELATIVE "${ROOT}/tests/r6/stats/r7/pins" "${ROOT}/tests/r6/stats/r7/pins/*.json")
if(NOT pin_files)
    list(APPEND failures "no runtime pin files found under ${ROOT}/tests/r6/stats/r7/pins")
endif()
foreach(pf IN LISTS pin_files)
    set(reason "")
    foreach(pr IN LISTS pin_reasons)
        string(FIND "${pr}" "${pf}|" at)
        if(at EQUAL 0)
            string(LENGTH "${pf}|" len)
            string(SUBSTRING "${pr}" ${len} -1 reason)
        endif()
    endforeach()
    if(reason STREQUAL "")
        list(APPEND failures "runtime pin ${pf} is neither covered nor excluded with a reason")
    else()
        message("runtime pin ${pf}: ${reason}")
    endif()
endforeach()

if(failures)
    string(REPLACE ";" "\n  " f "${failures}")
    message(FATAL_ERROR "r6_stats_parity_native failed (python leg ${python_note}):\n  ${f}")
endif()
message("r6_stats_parity_native: OK (${nentries} product calls, ${nrows} rows; ${summary}; python leg ${python_note})")
