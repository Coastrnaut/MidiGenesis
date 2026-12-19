// MG-2022 probe extension for platform.extension_isolation: a generator extension speaking the JSON-lines worker protocol
// (as plugins/sample_extension) that, when asked to generate, tries to get a usable IPv4 and IPv6 socket (create a UDP
// socket and bind it to the loopback address, port chosen by the system) and to create a Unix domain socket, and reports
// the outcome in the notes it returns: one note per attempt, pitch low + 1 when it succeeded, pitch low when it was
// refused. Linux refuses the socket itself; macOS's sandbox refuses the bind. It never connects or sends anything.
// Standalone, Qt-free.
#include <cstdlib>
#include <iostream>
#include <string>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
using SocketHandle = SOCKET;
static bool opened(SocketHandle s) { return s != INVALID_SOCKET; }
static void closeSocket(SocketHandle s) { closesocket(s); }
#ifndef AF_UNIX
#define AF_UNIX 1
#endif
#else
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
using SocketHandle = int;
static bool opened(SocketHandle s) { return s >= 0; }
static void closeSocket(SocketHandle s) { ::close(s); }
#endif

static long field(const std::string& line, const std::string& key, long def) {
    auto p = line.find("\"" + key + "\":");
    return p == std::string::npos ? def : std::strtol(line.c_str() + p + key.size() + 3, nullptr, 10);
}

// A usable internet socket: created and bound to the loopback address (no packet is sent).
static bool tryNetwork(int family) {
    SocketHandle s = ::socket(family, SOCK_DGRAM, 0);
    if (!opened(s)) return false;
    int rc = -1;
    if (family == AF_INET) {
        sockaddr_in a{};
        a.sin_family = AF_INET;
        a.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        rc = ::bind(s, reinterpret_cast<const sockaddr*>(&a), sizeof a);
    } else {
        sockaddr_in6 a{};
        a.sin6_family = AF_INET6;
        a.sin6_addr = in6addr_loopback;
        rc = ::bind(s, reinterpret_cast<const sockaddr*>(&a), sizeof a);
    }
    closeSocket(s);
    return rc == 0;
}

static bool tryUnix() {
    SocketHandle s = ::socket(AF_UNIX, SOCK_STREAM, 0);
    if (!opened(s)) return false;
    closeSocket(s);
    return true;
}

int main() {
#ifdef _WIN32
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);
#endif
    std::ios::sync_with_stdio(false);
    std::string line;
    while (std::getline(std::cin, line)) {
        if (line.find("\"type\":\"hello\"") != std::string::npos) {
            std::cout << "{\"type\":\"hello\",\"protocol\":1,\"name\":\"net-probe-extension\",\"version\":\"1.0.0\",\"capabilities\":[\"generator\"],"
                         "\"license\":{\"code\":\"MIT\",\"weights\":\"none\",\"approved\":true},\"resources\":{\"maxMemoryMb\":8}}\n"
                      << std::flush;
            continue;
        }
        if (line.find("\"type\":\"shutdown\"") != std::string::npos) return 0;
        if (line.find("\"type\":\"generate\"") != std::string::npos) {
            const long id = field(line, "id", 0), low = field(line, "low", 60);
            const bool v4 = tryNetwork(AF_INET), v6 = tryNetwork(AF_INET6), unix_ = tryUnix();
            std::cout << "{\"type\":\"result\",\"id\":" << id << ",\"notes\":["
                      << "{\"start\":0,\"duration\":100,\"pitch\":" << low + (v4 ? 1 : 0) << ",\"velocity\":80},"
                      << "{\"start\":240,\"duration\":100,\"pitch\":" << low + (v6 ? 1 : 0) << ",\"velocity\":80},"
                      << "{\"start\":480,\"duration\":100,\"pitch\":" << low + (unix_ ? 1 : 0) << ",\"velocity\":80}]}\n"
                      << std::flush;
        }
    }
    return 0;
}
