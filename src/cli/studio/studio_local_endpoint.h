#pragma once
// The loopback endpoint rule shared by `studio critique s5a` (MG-1196) and `studio critique run --provider local:qwen`
// (MG-1459): http://HOST[:PORT][/path], HOST may be a bracketed IPv6 literal, no user information, a valid port; a
// local model is reached only on a loopback host name. Qt-free, network-free: nothing here connects.
#include <algorithm>
#include <cctype>
#include <string>

#include "midigenesis/core/result.h"

namespace mg::studio {

struct LocalEndpoint {
    std::string scheme, host, port, authority, origin;
};

inline std::string localEndpointLower(std::string s) {
    for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

// Errors: studio.usage.endpoint.
inline Result<LocalEndpoint> parseLocalEndpoint(const std::string& url) {
    using RE = Result<LocalEndpoint>;
    const auto sep = url.find("://");
    if (sep == std::string::npos) return RE::fail("studio.usage.endpoint", "--endpoint must be an http:// URL such as http://127.0.0.1:1234");
    LocalEndpoint e;
    e.scheme = localEndpointLower(url.substr(0, sep));
    if (e.scheme != "http") return RE::fail("studio.usage.endpoint", "--endpoint must use http:// (a loopback LM Studio server); got '" + e.scheme + "'");
    std::string rest = url.substr(sep + 3);
    rest = rest.substr(0, rest.find_first_of("/?#"));
    if (rest.find('@') != std::string::npos) return RE::fail("studio.usage.endpoint", "--endpoint must not carry user information");
    if (!rest.empty() && rest.front() == '[') {
        const auto close = rest.find(']');
        if (close == std::string::npos) return RE::fail("studio.usage.endpoint", "--endpoint has an unclosed [ in its host");
        e.host = localEndpointLower(rest.substr(1, close - 1));
        rest = rest.substr(close + 1);
        if (!rest.empty() && rest.front() != ':') return RE::fail("studio.usage.endpoint", "--endpoint has text after its host");
        e.port = rest.empty() ? std::string() : rest.substr(1);
    } else {
        const auto colon = rest.rfind(':');
        e.host = localEndpointLower(colon == std::string::npos ? rest : rest.substr(0, colon));
        e.port = colon == std::string::npos ? std::string() : rest.substr(colon + 1);
    }
    if (e.host.empty()) return RE::fail("studio.usage.endpoint", "--endpoint has no host");
    if (e.port.empty()) e.port = "80";
    if (e.port.size() > 5 || !std::all_of(e.port.begin(), e.port.end(), [](char c) { return c >= '0' && c <= '9'; }) || std::stoi(e.port) < 1 ||
        std::stoi(e.port) > 65535)
        return RE::fail("studio.usage.endpoint", "--endpoint has an invalid port");
    const std::string hostText = e.host.find(':') != std::string::npos ? "[" + e.host + "]" : e.host;
    e.authority = hostText + ":" + e.port;
    e.origin = e.scheme + "://" + e.authority;  // the studio window's consent destination (scheme://host:port)
    return e;
}

inline bool loopbackHostName(const std::string& host) { return host == "127.0.0.1" || host == "::1" || host == "localhost"; }

}  // namespace mg::studio
