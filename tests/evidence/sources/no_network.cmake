# MG-1017 (the refactor plan F36, FR-009): mg_evidence (which carries `sources check`) links no network library, so no
# connection can be attempted at run time. The configure writes the link closure of mg_evidence (mg_link_closure of
# cmake/MidiGenesisQtFreeGuard.cmake, through imported targets and generator expressions) to CLOSURE; this check fails
# on any network item in it, proves itself on a planted closure (each planted item must be found), and checks that the
# configure-time guard mg_assert_qt_free(mg_evidence) is still called in tools/evidence/CMakeLists.txt.
#   cmake -DREPO=<source root> -DCLOSURE=<closure file> -P no_network.cmake
# Ends with FATAL_ERROR (non-zero exit) when a check fails; prints "r8_sources_no_network: OK ..." otherwise.
cmake_minimum_required(VERSION 3.21)
foreach(v REPO CLOSURE)
    if(NOT DEFINED ${v})
        message(FATAL_ERROR "no_network: -D${v}= is required")
    endif()
endforeach()

# network_items(<out_var> <items...>): the items naming a network library (Qt Network, Winsock, WinHTTP, WinINet, HTTP
# Server API, WebSocket, URL moniker, IP helper, DNS API, curl, OpenSSL, Boost.Asio, cpprestsdk).
function(network_items out)
    set(bad "")
    foreach(d IN LISTS ARGN)
        string(TOLOWER "${d}" low)
        if(low MATCHES "(^|[^a-z0-9_])(ws2_32|wsock32|mswsock|winhttp|wininet|httpapi|websocket|urlmon|iphlpapi|dnsapi|libcurl|curl|libssl|ssl|libcrypto|crypto|cpprest)(\.lib|\.so|\.a|\.dylib)?($|[^a-z0-9_])"
           OR low MATCHES "qt[0-9]*::network|qt[0-9]+network|curl::|openssl::|boost::asio|cpprestsdk::")
            list(APPEND bad "${d}")
        endif()
    endforeach()
    set(${out} "${bad}" PARENT_SCOPE)
endfunction()

set(failures 0)
if(NOT EXISTS "${CLOSURE}")
    message(FATAL_ERROR "no_network: closure file ${CLOSURE} not found (configure first)")
endif()
file(STRINGS "${CLOSURE}" items)
list(LENGTH items n)
if(n EQUAL 0)
    message("FAIL no_network: empty link closure")
    math(EXPR failures "${failures} + 1")
endif()
network_items(bad ${items})
foreach(b IN LISTS bad)
    message("FAIL no_network: mg_evidence links the network library ${b}")
    math(EXPR failures "${failures} + 1")
endforeach()

# Self-test: every planted network item is found, the clean items are not.
set(planted mg_core ws2_32 Qt6::Network winhttp.lib CURL::libcurl OpenSSL::SSL mg_ledger_lib)
network_items(found ${planted})
if(NOT found STREQUAL "ws2_32;Qt6::Network;winhttp.lib;CURL::libcurl;OpenSSL::SSL")
    message("FAIL no_network: planted closure gave [${found}]")
    math(EXPR failures "${failures} + 1")
endif()

file(READ "${REPO}/tools/evidence/CMakeLists.txt" cm)
if(NOT cm MATCHES "CALL mg_assert_qt_free mg_evidence")
    message("FAIL no_network: the configure-time guard mg_assert_qt_free(mg_evidence) is gone")
    math(EXPR failures "${failures} + 1")
endif()

if(failures GREATER 0)
    message(FATAL_ERROR "r8_sources_no_network: ${failures} failure(s)")
endif()
message("r8_sources_no_network: OK ${n} closure items, none a network library; planted items found; guard in place")
