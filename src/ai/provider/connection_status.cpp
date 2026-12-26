// AI connection status (MG-590). Contract: specs/590-mg-590-connection-status-and-fallback/contracts/connection-status.md.
#include "midigenesis/ai/connection_status.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <optional>
#include <string>
#include <vector>

#include <utility>

#include "midigenesis/ai/failover_policy.h"
#include "midigenesis/ai/privacy.h"

namespace mg::ai {

std::string_view connectionStateName(ConnectionState s) {
    switch (s) {
        case ConnectionState::Offline: return "offline";
        case ConnectionState::Connecting: return "connecting";
        case ConnectionState::Connected: return "connected";
        case ConnectionState::Paused: return "paused";
        case ConnectionState::Error: return "error";
    }
    return "offline";
}

std::string_view connectionCauseName(ConnectionCause c) {
    switch (c) {
        case ConnectionCause::None: return "none";
        case ConnectionCause::NotConnected: return "not_connected";
        case ConnectionCause::UserOffline: return "user_offline";
        case ConnectionCause::ConsentMissing: return "consent_missing";
        case ConnectionCause::InvalidKey: return "invalid_key";
        case ConnectionCause::RateLimited: return "rate_limited";
        case ConnectionCause::BudgetStop: return "budget_stop";
        case ConnectionCause::Outage: return "outage";
        case ConnectionCause::Network: return "network";
        case ConnectionCause::Other: return "other";
        case ConnectionCause::LocalUnavailable: return "local_unavailable";
        case ConnectionCause::LocalSlow: return "local_slow";
        case ConnectionCause::Timeout: return "timeout";
    }
    return "other";
}

std::optional<FailureConsequence> connectionConsequence(const ProviderFailure& f) {
    if (f.code == kPrivacyTextTooLong) return std::nullopt;  // MG-4314: the request was too long; the connection is as it was
    // MG-493 decides what pauses (rate limit, spend limit, overload): those are Paused, never retried automatically.
    const auto d = decideFailover(f, false);
    if (d.action == FailoverAction::Pause && d.reason) {
        switch (*d.reason) {
            case PauseReason::RateLimited: return FailureConsequence{ConnectionState::Paused, ConnectionCause::RateLimited};
            case PauseReason::SpendLimit: return FailureConsequence{ConnectionState::Paused, ConnectionCause::BudgetStop};
            case PauseReason::Overloaded: return FailureConsequence{ConnectionState::Paused, ConnectionCause::Outage};
        }
    }
    switch (f.kind) {
        case FailureKind::Authentication:
        case FailureKind::Permission:
        case FailureKind::CredentialMissing: return FailureConsequence{ConnectionState::Error, ConnectionCause::InvalidKey};
        case FailureKind::RateLimited: return FailureConsequence{ConnectionState::Paused, ConnectionCause::RateLimited};
        case FailureKind::SpendLimit:
        case FailureKind::LimitExceeded: return FailureConsequence{ConnectionState::Paused, ConnectionCause::BudgetStop};
        case FailureKind::Overloaded:
        case FailureKind::ServerError: return FailureConsequence{ConnectionState::Error, ConnectionCause::Outage};
        case FailureKind::Network: return FailureConsequence{ConnectionState::Error, ConnectionCause::Network};
        // MG-2580: a timeout is not a connection failure: the provider was reached but did not answer in time.
        case FailureKind::Timeout: return FailureConsequence{ConnectionState::Error, ConnectionCause::Timeout};
        case FailureKind::ConsentRequired: return FailureConsequence{ConnectionState::Offline, ConnectionCause::ConsentMissing};
        case FailureKind::Offline:
        case FailureKind::PolicyRefused:
        case FailureKind::RemoteFallbackRefused:
        case FailureKind::NotFound: return FailureConsequence{ConnectionState::Error, ConnectionCause::Other};
        // Request-level outcomes: the connection itself is fine (or the person cancelled).
        case FailureKind::None:
        case FailureKind::InvalidRequest:
        case FailureKind::Cancelled:
        case FailureKind::MalformedResponse:
        case FailureKind::Refusal:
        case FailureKind::Unsupported:
        case FailureKind::ContextExhausted: return std::nullopt;
    }
    return std::nullopt;
}

namespace {

std::string causeText(ConnectionCause c) {
    switch (c) {
        case ConnectionCause::InvalidKey: return "invalid or missing key";
        case ConnectionCause::RateLimited: return "rate limit";
        case ConnectionCause::BudgetStop: return "budget limit";
        case ConnectionCause::Outage: return "provider unavailable";
        case ConnectionCause::Network: return "not reachable";
        case ConnectionCause::ConsentMissing: return "consent needed";
        case ConnectionCause::UserOffline: return "your choice";
        case ConnectionCause::Other: return "provider refused";
        case ConnectionCause::LocalUnavailable: return "local model unavailable";
        case ConnectionCause::LocalSlow: return "local model slow";
        case ConnectionCause::Timeout: return "no answer in time";
        case ConnectionCause::None:
        case ConnectionCause::NotConnected: return "";
    }
    return "";
}

std::string label(const ConnectionStatus& s) { return s.providerLabel.empty() ? std::string("the AI provider") : s.providerLabel; }

}  // namespace

std::string uncertainRequestsNote(std::size_t n) {
    if (n == 0) return {};
    return "; " + std::to_string(n) + (n == 1 ? " request" : " requests") + " with no known outcome, not resent";
}

std::string connectionStatusText(const ConnectionStatus& s, std::size_t uncertainRequests) {
    return connectionStatusText(s) + uncertainRequestsNote(uncertainRequests);
}

std::string connectionStatusText(const ConnectionStatus& s) {
    switch (s.state) {
        case ConnectionState::Offline:
            if (s.cause == ConnectionCause::ConsentMissing) return "AI: offline, consent needed for " + label(s);
            if (s.cause == ConnectionCause::UserOffline) return "AI: offline (your choice)";
            return "AI: offline";
        case ConnectionState::Connecting:
            return "AI: connecting to " + label(s) + (s.model.empty() ? std::string() : ", " + s.model);
        case ConnectionState::Connected:
            return "AI: connected, " + label(s) + (s.model.empty() ? std::string() : ", " + s.model) +
                   (s.lastRequestCancelled ? std::string(" (last request cancelled)") : std::string());
        case ConnectionState::Paused: return "AI: paused (" + causeText(s.cause) + "), working offline";
        case ConnectionState::Error: return "AI: error (" + causeText(s.cause) + "), working offline";
    }
    return "AI: offline";
}

ConnectionTransition ConnectionStatusMachine::apply(ConnectionStatus next, std::optional<ConnectionAnnouncement> a, ConnectionAction action) {
    ConnectionTransition t;
    const bool same = next.state == status_.state && next.cause == status_.cause && next.provider == status_.provider &&
                      next.model == status_.model && next.offlineFallback == status_.offlineFallback &&
                      next.retryAvailable == status_.retryAvailable && next.failureCode == status_.failureCode &&
                      next.lastRequestCancelled == status_.lastRequestCancelled;
    if (same && action == ConnectionAction::None) {
        t.status = status_;
        return t;
    }
    next.sequence = status_.sequence + 1;
    status_ = std::move(next);
    t.changed = true;
    t.status = status_;
    t.announcement = std::move(a);
    t.action = action;
    return t;
}

ConnectionTransition ConnectionStatusMachine::connectRequested(ProviderKind provider, std::string providerLabel, std::string model) {
    if (provider == ProviderKind::Offline) return wentOffline();
    ConnectionStatus n;
    n.state = ConnectionState::Connecting;
    n.cause = ConnectionCause::None;
    n.provider = provider;
    n.providerLabel = std::move(providerLabel);
    n.model = std::move(model);
    n.offlineFallback = false;
    n.retryAvailable = false;
    return apply(n, ConnectionAnnouncement{AnnouncementLevel::Polite, "Connecting to " + label(n) + "."});
}

ConnectionTransition ConnectionStatusMachine::connected(std::string model) {
    if (status_.provider == ProviderKind::Offline) return apply(status_, std::nullopt);  // nothing chosen: ignored
    ConnectionStatus n = status_;
    n.state = ConnectionState::Connected;
    n.cause = ConnectionCause::None;
    if (!model.empty()) n.model = std::move(model);
    n.failureCode.clear();
    n.httpStatus = 0;
    n.retryAfterMs = -1;
    n.offlineFallback = false;
    n.retryAvailable = false;
    n.lastRequestCancelled = false;
    const bool wasConnected = status_.state == ConnectionState::Connected;
    std::optional<ConnectionAnnouncement> a;
    if (!wasConnected) a = ConnectionAnnouncement{AnnouncementLevel::Polite, "AI connected: " + label(n) + (n.model.empty() ? "" : ", " + n.model) + "."};
    return apply(n, a);
}

ConnectionTransition ConnectionStatusMachine::failed(const ProviderFailure& f) {
    if (status_.provider == ProviderKind::Offline) return apply(status_, std::nullopt);
    const bool local = status_.provider == ProviderKind::LocalCompatible;
    // MG-2299: a cancelled local request keeps the connection and is named in the status (once).
    if (local && f.kind == FailureKind::Cancelled) {
        if (status_.state != ConnectionState::Connected || status_.lastRequestCancelled) return apply(status_, std::nullopt);
        ConnectionStatus n = status_;
        n.lastRequestCancelled = true;
        return apply(n, ConnectionAnnouncement{AnnouncementLevel::Polite,
                                               "Request to " + label(n) + " cancelled. Nothing was resent; the connection is kept."});
    }
    auto c = connectionConsequence(f);
    if (!c) return apply(status_, std::nullopt);  // request-level failure: the connection is unchanged
    if (local && f.kind == FailureKind::Network) c->cause = ConnectionCause::LocalUnavailable;
    if (local && f.kind == FailureKind::Timeout) c->cause = ConnectionCause::LocalSlow;
    ConnectionStatus n = status_;
    n.lastRequestCancelled = false;
    n.state = c->state;
    n.cause = c->cause;
    n.failureCode = f.code;
    n.httpStatus = f.httpStatus;
    n.retryAfterMs = f.retryAfterMs;
    n.offlineFallback = true;
    n.retryAvailable = true;
    std::string what;
    switch (c->cause) {
        case ConnectionCause::InvalidKey: what = label(n) + " did not accept the key"; break;
        case ConnectionCause::RateLimited: what = label(n) + " reached its rate limit"; break;
        case ConnectionCause::BudgetStop: what = label(n) + " stopped at a budget limit"; break;
        case ConnectionCause::Outage: what = label(n) + " is unavailable at the moment"; break;
        case ConnectionCause::Network: what = label(n) + " could not be reached"; break;
        case ConnectionCause::Timeout: what = label(n) + " did not answer in time"; break;
        case ConnectionCause::LocalUnavailable:
            what = label(n) + " is unavailable: the local model server is not running or refused the connection";
            break;
        case ConnectionCause::LocalSlow: what = label(n) + " is slow: the local model server did not answer in time"; break;
        case ConnectionCause::ConsentMissing: what = label(n) + " needs your consent first"; break;
        default: what = label(n) + " refused the connection"; break;
    }
    if (f.code == kAccountUnusableCode) what = label(n) + " was not asked: " + f.message;
    std::string text = what + ". MidiGenesis continues offline; nothing was resent and no other provider was used.";
    if (n.retryAfterMs >= 0) text += " The provider suggests waiting " + std::to_string((n.retryAfterMs + 999) / 1000) + " s.";
    text += " Choose Retry to check again.";
    return apply(n, ConnectionAnnouncement{AnnouncementLevel::Assertive, text});
}

ConnectionTransition ConnectionStatusMachine::budgetStopped() {
    if (status_.provider == ProviderKind::Offline) return apply(status_, std::nullopt);
    ConnectionStatus n = status_;
    n.state = ConnectionState::Paused;
    n.cause = ConnectionCause::BudgetStop;
    n.lastRequestCancelled = false;
    n.failureCode = "ws.budget.exceeded";
    n.httpStatus = 0;
    n.retryAfterMs = -1;
    n.offlineFallback = true;
    n.retryAvailable = true;
    return apply(n, ConnectionAnnouncement{AnnouncementLevel::Assertive,
                                           "The AI request was stopped at your cost limit. MidiGenesis continues offline; nothing was resent. "
                                           "Raise the limit, then choose Retry."});
}

ConnectionTransition ConnectionStatusMachine::retryRequested() {
    if (!status_.retryAvailable || status_.state == ConnectionState::Connecting || status_.provider == ProviderKind::Offline)
        return apply(status_, std::nullopt);
    ConnectionStatus n = status_;
    n.state = ConnectionState::Connecting;
    n.lastRequestCancelled = false;
    n.retryAvailable = false;  // one check at a time; the fallback stays until the check succeeds
    return apply(n, ConnectionAnnouncement{AnnouncementLevel::Polite, "Checking " + label(n) + " again."}, ConnectionAction::CheckConnection);
}

ConnectionTransition ConnectionStatusMachine::wentOffline() {
    ConnectionStatus n;
    n.state = ConnectionState::Offline;
    n.cause = ConnectionCause::UserOffline;
    n.provider = ProviderKind::Offline;
    std::optional<ConnectionAnnouncement> a;
    if (status_.state != ConnectionState::Offline || status_.cause != ConnectionCause::UserOffline)
        a = ConnectionAnnouncement{AnnouncementLevel::Polite, "AI is off: working offline."};
    return apply(n, a);
}

// MG-660 (R6-047): loopback-bind check and relay audit. Pure functions; see connection_status.h.
namespace {

std::string lowerAsciiCopy(std::string_view s) {
    std::string o(s);
    for (auto& c : o) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return o;
}

std::string_view trimView(std::string_view s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.remove_prefix(1);
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.remove_suffix(1);
    return s;
}

// Dotted-quad IPv4 (exactly four decimal parts 0..255, no leading sign, at most 3 digits each).
std::optional<std::array<int, 4>> parseIpv4(std::string_view s) {
    std::array<int, 4> out{};
    int part = 0;
    std::size_t i = 0;
    while (part < 4) {
        if (i >= s.size() || !std::isdigit(static_cast<unsigned char>(s[i]))) return std::nullopt;
        int v = 0, digits = 0;
        while (i < s.size() && std::isdigit(static_cast<unsigned char>(s[i]))) {
            v = v * 10 + (s[i] - '0');
            if (++digits > 3) return std::nullopt;
            ++i;
        }
        if (v > 255) return std::nullopt;
        out[static_cast<std::size_t>(part++)] = v;
        if (part < 4) {
            if (i >= s.size() || s[i] != '.') return std::nullopt;
            ++i;
        }
    }
    if (i != s.size()) return std::nullopt;
    return out;
}

// IPv6 text (RFC 4291 2.2: hex groups, one "::", optional trailing dotted quad) -> 8 groups.
std::optional<std::array<unsigned, 8>> parseIpv6(std::string_view s) {
    if (s.empty()) return std::nullopt;
    std::vector<unsigned> head, tail;
    bool compressed = false;
    std::vector<unsigned>* cur = &head;
    std::size_t i = 0;
    if (s.size() >= 2 && s[0] == ':' && s[1] == ':') {
        compressed = true;
        cur = &tail;
        i = 2;
        if (i == s.size()) return std::array<unsigned, 8>{};
    } else if (s[0] == ':') {
        return std::nullopt;
    }
    while (i < s.size()) {
        // a trailing IPv4 part
        const std::size_t colon = s.find(':', i);
        const std::string_view piece = s.substr(i, colon == std::string_view::npos ? std::string_view::npos : colon - i);
        if (colon == std::string_view::npos && piece.find('.') != std::string_view::npos) {
            auto v4 = parseIpv4(piece);
            if (!v4) return std::nullopt;
            cur->push_back(static_cast<unsigned>((*v4)[0] << 8 | (*v4)[1]));
            cur->push_back(static_cast<unsigned>((*v4)[2] << 8 | (*v4)[3]));
            i = s.size();
            break;
        }
        if (piece.empty() || piece.size() > 4) return std::nullopt;
        unsigned v = 0;
        for (char c : piece) {
            if (!std::isxdigit(static_cast<unsigned char>(c))) return std::nullopt;
            v = v * 16 + static_cast<unsigned>(std::isdigit(static_cast<unsigned char>(c)) ? c - '0' : (std::tolower(static_cast<unsigned char>(c)) - 'a' + 10));
        }
        cur->push_back(v);
        if (colon == std::string_view::npos) {
            i = s.size();
            break;
        }
        i = colon + 1;
        if (i < s.size() && s[i] == ':') {
            if (compressed) return std::nullopt;  // a second "::"
            compressed = true;
            cur = &tail;
            ++i;
            if (i == s.size()) break;
        } else if (i == s.size()) {
            return std::nullopt;  // trailing single colon
        }
    }
    const std::size_t n = head.size() + tail.size();
    if (compressed ? n > 7 : n != 8) return std::nullopt;
    std::array<unsigned, 8> out{};
    for (std::size_t k = 0; k < head.size(); ++k) out[k] = head[k];
    for (std::size_t k = 0; k < tail.size(); ++k) out[8 - tail.size() + k] = tail[k];
    return out;
}

// "[::1]" -> "::1"; "fe80::1%eth0" -> "fe80::1".
std::string_view stripAddress(std::string_view s) {
    s = trimView(s);
    if (s.size() >= 2 && s.front() == '[' && s.back() == ']') s = s.substr(1, s.size() - 2);
    if (const auto pct = s.find('%'); pct != std::string_view::npos && s.find(':') != std::string_view::npos) s = s.substr(0, pct);
    return s;
}

bool isIpLiteral(std::string_view host) { return classifyAddress(host) != AddressClass::Invalid; }

ConnectionWarning warn(std::string code, std::string subject, std::string text) {
    return ConnectionWarning{std::move(code), std::move(subject), std::move(text)};
}

struct RelayEntry {
    const char* suffix;
    const char* service;
};
const RelayEntry kRelays[] = {
    {"ngrok.io", "ngrok"},
    {"ngrok.app", "ngrok"},
    {"ngrok-free.app", "ngrok"},
    {"ngrok.dev", "ngrok"},
    {"ngrok-free.dev", "ngrok"},
    {"trycloudflare.com", "Cloudflare quick tunnel"},
    {"loca.lt", "localtunnel"},
    {"localtunnel.me", "localtunnel"},
    {"serveo.net", "serveo"},
    {"serveousercontent.com", "serveo"},
    {"localhost.run", "localhost.run"},
    {"lhr.life", "localhost.run"},
    {"lhr.rocks", "localhost.run"},
    {"pagekite.me", "PageKite"},
    {"ts.net", "Tailscale Funnel"},
    {"tunnelmole.net", "Tunnelmole"},
    {"loclx.io", "LocalXpose"},
    {"localxpose.io", "LocalXpose"},
    {"devtunnels.ms", "Microsoft dev tunnels"},
    {"bore.pub", "bore"},
    {"telebit.cloud", "Telebit"},
};

// Bare host from a host or origin: scheme, user info, path, port, brackets and a trailing dot removed; lower case.
std::string normaliseHost(std::string_view in) {
    std::string_view s = trimView(in);
    if (const auto sch = s.find("://"); sch != std::string_view::npos) s = s.substr(sch + 3);
    if (const auto slash = s.find_first_of("/?#"); slash != std::string_view::npos) s = s.substr(0, slash);
    if (const auto at = s.rfind('@'); at != std::string_view::npos) s = s.substr(at + 1);
    if (!s.empty() && s.front() == '[') {
        const auto close = s.find(']');
        s = close == std::string_view::npos ? s.substr(1) : s.substr(1, close - 1);
    } else if (std::count(s.begin(), s.end(), ':') == 1) {
        s = s.substr(0, s.find(':'));
    }
    while (!s.empty() && s.back() == '.') s.remove_suffix(1);
    return lowerAsciiCopy(s);
}

}  // namespace

AddressClass classifyAddress(std::string_view address) {
    const std::string_view a = stripAddress(address);
    if (auto v4 = parseIpv4(a)) {
        if ((*v4)[0] == 127) return AddressClass::Loopback;
        if ((*v4)[0] == 0 && (*v4)[1] == 0 && (*v4)[2] == 0 && (*v4)[3] == 0) return AddressClass::Wildcard;
        return AddressClass::NonLoopback;
    }
    if (a.find(':') == std::string_view::npos) return AddressClass::Invalid;
    auto v6 = parseIpv6(a);
    if (!v6) return AddressClass::Invalid;
    const auto& g = *v6;
    const bool zeroHead = g[0] == 0 && g[1] == 0 && g[2] == 0 && g[3] == 0 && g[4] == 0;
    if (zeroHead && g[5] == 0 && g[6] == 0 && g[7] == 0) return AddressClass::Wildcard;
    if (zeroHead && g[5] == 0 && g[6] == 0 && g[7] == 1) return AddressClass::Loopback;
    if (zeroHead && g[5] == 0xffff) return (g[6] >> 8) == 127 ? AddressClass::Loopback : AddressClass::NonLoopback;
    return AddressClass::NonLoopback;
}

std::string_view addressClassName(AddressClass c) {
    switch (c) {
        case AddressClass::Loopback: return "loopback";
        case AddressClass::Wildcard: return "wildcard";
        case AddressClass::NonLoopback: return "non_loopback";
        case AddressClass::Invalid: return "invalid";
    }
    return "invalid";
}

std::vector<ConnectionWarning> localBindWarnings(const BindObservation& obs) {
    std::vector<ConnectionWarning> out;
    auto add = [&out](ConnectionWarning w) {
        for (const auto& x : out)
            if (x.code == w.code && x.subject == w.subject) return;
        out.push_back(std::move(w));
    };
    const std::string host(trimView(obs.endpointHost));
    std::vector<std::string> resolved = obs.resolvedAddresses;
    if (resolved.empty() && isIpLiteral(host)) resolved.push_back(host);
    if (resolved.empty()) {
        add(warn("ai.local.bind_unknown", host.empty() ? std::string("(no host)") : host,
                 "The local model server address \"" + host + "\" was not resolved, so it is not known to be on this computer only; "
                 "the studio asks for your consent before contacting it."));
    }
    for (const auto& r : resolved)
        if (classifyAddress(r) != AddressClass::Loopback)
            add(warn("ai.local.resolves_non_loopback", r,
                     "The local model server address resolves to " + r + ", which is not a loopback address of this computer; "
                     "requests could leave this computer, so the studio asks for your consent first."));
    for (const auto& l : obs.listenAddresses) {
        switch (classifyAddress(l)) {
            case AddressClass::Loopback: break;
            case AddressClass::Wildcard:
                add(warn("ai.local.bind_all_interfaces", l,
                         "The local model server listens on " + l + " (every network interface), so other computers on the network "
                         "can reach it; the studio asks for your consent before contacting it."));
                break;
            case AddressClass::NonLoopback:
            case AddressClass::Invalid:
                add(warn("ai.local.bind_non_loopback", l,
                         "The local model server listens on " + l + ", which is not a loopback address, so other computers may reach "
                         "it; the studio asks for your consent before contacting it."));
                break;
        }
    }
    return out;
}

const std::vector<std::string>& relayHostSuffixes() {
    static const std::vector<std::string> v = [] {
        std::vector<std::string> s;
        for (const auto& r : kRelays) s.emplace_back(r.suffix);
        return s;
    }();
    return v;
}

std::vector<ConnectionWarning> auditHosts(const std::vector<std::string>& hosts) {
    std::vector<ConnectionWarning> out;
    for (const auto& h : hosts) {
        const std::string host = normaliseHost(h);
        if (host.empty()) continue;
        for (const auto& r : kRelays) {
            const std::string_view suf = r.suffix;
            const bool match = host == suf ||
                               (host.size() > suf.size() && host.compare(host.size() - suf.size(), suf.size(), suf) == 0 &&
                                host[host.size() - suf.size() - 1] == '.');
            if (match) {
                out.push_back(warn("ai.host.relay_endpoint", host,
                                   "The host " + host + " belongs to the public relay service " + r.service +
                                       ", which forwards requests to another computer you cannot see; review it before allowing it."));
                break;
            }
        }
    }
    return out;
}

}  // namespace mg::ai
