# Qt-free core guard (build change B6, owner 2026-12-03).
#
# Worktree agents no longer build the Qt-free core tree (windows-msvc-core*); only gates and CI do. This guard keeps
# the MG-009 contract checked on every configure of the main tree: mg_assert_qt_free(mg_core) walks the whole link
# closure of mg_core (LINK_LIBRARIES and INTERFACE_LINK_LIBRARIES, recursively, through imported targets and targets
# named inside generator expressions) and stops the configure with FATAL_ERROR when a Qt target or a network library
# is reachable. It also runs in the core tree, where it finds nothing. Usable in script mode (cmake -P) as well; the
# negative test is tests/cmake/qt_free_guard_test.cmake (CTest build.qt_free_core_guard).
#
# mg_link_closure() is the shared walk; _mg_test_qt_level() in tests/cmake/MidiGenesisTestRunners.cmake uses it too.

# mg_link_closure(<target> <out_var> [FOLLOW_IMPORTED] [FOLLOW_GENEX])
# Every link item reachable from <target> (each "$<LINK_ONLY:x>" unwrapped to x), in walk order without duplicates.
# Non-imported targets are always followed; imported targets only with FOLLOW_IMPORTED; targets named inside other
# generator expressions only with FOLLOW_GENEX (the generator expression text itself is still reported).
# The target that first linked each item is remembered; mg_link_path() turns it into a readable chain.
function(mg_link_closure target out_var)
    cmake_parse_arguments(PARSE_ARGV 2 arg "FOLLOW_IMPORTED;FOLLOW_GENEX" "" "")
    set(items "")
    set(stack ${target})
    set(seen "")
    while(stack)
        list(POP_BACK stack t)
        if(t IN_LIST seen)
            continue()
        endif()
        list(APPEND seen ${t})
        foreach(prop LINK_LIBRARIES INTERFACE_LINK_LIBRARIES)
            get_target_property(v ${t} ${prop})
            if(NOT v)
                continue()
            endif()
            foreach(d IN LISTS v)
                string(REGEX REPLACE "^\\$<LINK_ONLY:(.*)>$" "\\1" d "${d}")
                if(NOT d IN_LIST items)
                    list(APPEND items "${d}")
                    set_property(GLOBAL PROPERTY _MG_LINK_PARENT_${d} "${t}")
                endif()
                set(next "")
                if(d MATCHES "\\$<")
                    if(arg_FOLLOW_GENEX)
                        string(REGEX MATCHALL "[A-Za-z_][A-Za-z0-9_.+-]*(::[A-Za-z0-9_.+-]+)*" tokens "${d}")
                        list(APPEND next ${tokens})
                    endif()
                else()
                    list(APPEND next "${d}")
                endif()
                foreach(n IN LISTS next)
                    if(TARGET "${n}")
                        get_target_property(imported "${n}" IMPORTED)
                        if(NOT imported OR arg_FOLLOW_IMPORTED)
                            if(NOT n IN_LIST items AND NOT n IN_LIST seen AND NOT n IN_LIST stack)
                                # Named only inside a generator expression: remember who linked it for the path.
                                set_property(GLOBAL PROPERTY _MG_LINK_PARENT_${n} "${t}")
                            endif()
                            list(APPEND stack "${n}")
                        endif()
                    endif()
                endforeach()
            endforeach()
        endforeach()
    endwhile()
    set(${out_var} ${items} PARENT_SCOPE)
endfunction()

# mg_link_path(<root> <item> <out_var>): "root -> a -> ... -> item" for an item reported by the last mg_link_closure().
function(mg_link_path root item out_var)
    set(path "${item}")
    set(cur "${item}")
    set(guard 0)
    while(NOT cur STREQUAL root AND guard LESS 200)
        get_property(parent GLOBAL PROPERTY _MG_LINK_PARENT_${cur})
        if(NOT parent)
            break()
        endif()
        set(path "${parent} -> ${path}")
        set(cur "${parent}")
        math(EXPR guard "${guard} + 1")
    endwhile()
    set(${out_var} "${path}" PARENT_SCOPE)
endfunction()

# mg_qt_free_violations(<target> <out_var>): the Qt and network items reachable from <target>, each as
# "<kind>: <path>". Qt: any Qt5/Qt6/Qt:: target or Qt library file (Qt6Core.lib, Qt6Networkd.lib ...). Network: Qt
# Network, Winsock (ws2_32, wsock32, mswsock), WinHTTP, WinINet, HTTP Server API, WebSocket, URL moniker, IP helper,
# DNS API, libcurl, OpenSSL/libssl/libcrypto, Boost.Asio and cpprestsdk.
function(mg_qt_free_violations target out_var)
    mg_link_closure(${target} items FOLLOW_IMPORTED FOLLOW_GENEX)
    set(bad "")
    foreach(d IN LISTS items)
        set(kind "")
        string(TOLOWER "${d}" low)
        if(low MATCHES "(^|[^a-z0-9_])(ws2_32|wsock32|mswsock|winhttp|wininet|httpapi|websocket|urlmon|iphlpapi|dnsapi|libcurl|curl|libssl|ssl|libcrypto|crypto|cpprest)(\\.lib)?($|[^a-z0-9_])"
           OR low MATCHES "qt[0-9]*::network|qt[0-9]+network|curl::|openssl::|boost::asio|cpprestsdk::")
            set(kind "network")
        elseif(d MATCHES "(^|[^A-Za-z0-9_])Qt[0-9]*::|(^|[^A-Za-z0-9_])Qt[0-9]+[A-Z]")
            set(kind "Qt")
        endif()
        if(kind)
            mg_link_path(${target} "${d}" path)
            list(APPEND bad "${kind}: ${path}")
        endif()
    endforeach()
    set(${out_var} ${bad} PARENT_SCOPE)
endfunction()

# mg_assert_qt_free(<target>): FATAL_ERROR naming every Qt or network item reachable from <target>.
function(mg_assert_qt_free target)
    if(NOT TARGET ${target})
        message(FATAL_ERROR "Qt-free guard: target ${target} does not exist")
    endif()
    mg_qt_free_violations(${target} bad)
    if(bad)
        list(JOIN bad "\n  " text)
        message(FATAL_ERROR "Architecture violation (MG-009, B6 Qt-free guard): ${target} must never link Qt or a "
                            "network library, but its link closure reaches:\n  ${text}")
    endif()
    mg_link_closure(${target} items FOLLOW_IMPORTED FOLLOW_GENEX)
    list(LENGTH items n)
    message(STATUS "Qt-free guard: ${target} link closure (${n} items) reaches no Qt and no network library")
endfunction()
