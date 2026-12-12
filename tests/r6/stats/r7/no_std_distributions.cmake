# MG-898 governance.r7_stats_no_std_distributions (round7-plan.md section 3, determinism criterion 3): the stats.py C++
# port resamples only with its own specified generators (mg::RandomStream and the random.Random port), never with a
# standard-library distribution, engine or shuffle whose output is implementation-defined. Scans
# src/analysis/stats/experiment_stats* (MG-1029 capability folder) and include/midigenesis/analysis/experiment_stats*
# under ROOT, then a planted copy with std::normal_distribution under WORK, which must be reported (file and line).
# Exit code and the OK line decide.
#   cmake -DROOT=<source tree> -DWORK=<scratch dir> -P no_std_distributions.cmake
cmake_minimum_required(VERSION 3.25)
foreach(_v ROOT WORK)
    if(NOT ${_v})
        message(FATAL_ERROR "no_std_distributions: pass -D${_v}=...")
    endif()
endforeach()

set(_pattern "std::[a-z_]+_distribution|std::(mt19937|mt19937_64|minstd_rand0?|ranlux[0-9a-z_]*|knuth_b|default_random_engine|random_device|shuffle|sample|random_shuffle)|(^|[^a-zA-Z0-9_:.])s?rand[ \t]*[(]")

# Prints one line per finding and returns their count in out_var.
function(scan out_var base)
    file(GLOB _files "${base}/src/analysis/stats/experiment_stats*" "${base}/include/midigenesis/analysis/experiment_stats*")
    set(_n 0)
    foreach(_f IN LISTS _files)
        file(STRINGS "${_f}" _lines)
        set(_no 0)
        foreach(_l IN LISTS _lines)
            math(EXPR _no "${_no} + 1")
            if(_l MATCHES "${_pattern}")
                file(RELATIVE_PATH _rel "${base}" "${_f}")
                message("finding: ${_rel}:${_no}: ${CMAKE_MATCH_0}")
                math(EXPR _n "${_n} + 1")
            endif()
        endforeach()
    endforeach()
    list(LENGTH _files _count)
    set(${out_var} ${_n} PARENT_SCOPE)
    set(${out_var}_files ${_count} PARENT_SCOPE)
endfunction()

scan(_tree "${ROOT}")
if(_tree_files EQUAL 0)
    message(FATAL_ERROR "r7_stats_no_std_distributions: no experiment_stats file found under ${ROOT}")
endif()
if(_tree GREATER 0)
    message(FATAL_ERROR "r7_stats_no_std_distributions: ${_tree} standard-library random use(s) in the stats port")
endif()

# planted case: one file with a standard-library distribution must be reported
file(REMOVE_RECURSE "${WORK}")
file(MAKE_DIRECTORY "${WORK}/src/analysis/stats")
file(WRITE "${WORK}/src/analysis/stats/experiment_stats_planted.cpp"
     "#include <random>\nstd::mt19937_64 engine(1);\ndouble draw() { std::normal_distribution<double> d(0.0, 1.0); return d(engine); }\n")
scan(_planted "${WORK}")
if(NOT _planted GREATER 0)
    message(FATAL_ERROR "r7_stats_no_std_distributions: the planted std::normal_distribution was not reported")
endif()
message("r7_stats_no_std_distributions: OK (${_tree_files} files clean; planted violation reported ${_planted} time(s))")
