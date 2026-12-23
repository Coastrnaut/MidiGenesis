// MG-139 provider networking policy, hardened by MG-170 (canonical literals, mapped IPv6, IDN, local profiles,
// resolution checks).
#include "midigenesis/qt/netpolicy.h"
#include "midigenesis/qt/transport_counters.h"
#include "midigenesis/ai/connection_status.h"
#include "midigenesis/qt/usersettings.h"

#include <QHostInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSettings>
#include <algorithm>
#include <optional>

#include <memory>

#include <memory>

namespace mg::qt {

namespace {
PolicyDecision refuse(const char* code, const QString& reason) { return {false, QString::fromLatin1(code), reason, {}}; }

QString normaliseHost(QString h) {
    h = h.toLower();
    if (h.endsWith('.')) h.chop(1);
    return h;
}

// Host names compared in ASCII-compatible (punycode) form so look-alike Unicode names never match.
QString aceHost(const QString& h) {
    const QByteArray ace = QUrl::toAce(h);
    return normaliseHost(ace.isEmpty() ? h : QString::fromLatin1(ace));
}

bool isLoopbackHost(const QString& host) {
    if (host == "localhost") return true;
    QHostAddress a;
    return a.setAddress(host) && a.isLoopback();
}

bool isMappedV4(const QHostAddress& a) {
    if (a.protocol() != QAbstractSocket::IPv6Protocol) return false;
    bool mapped = false;
    (void)a.toIPv4Address(&mapped);
    return mapped;
}

// MG-4072: the IPv4 address carried by a NAT64 (64:ff9b::/96, RFC 6052: the low 32 bits) or 6to4 (2002::/16, RFC 3056:
// bits 16-47) address; nullopt for any other address.
std::optional<QHostAddress> carriedIPv4(const QHostAddress& a) {
    if (a.protocol() != QAbstractSocket::IPv6Protocol) return std::nullopt;
    const Q_IPV6ADDR b = a.toIPv6Address();
    static const quint8 nat64[12] = {0x00, 0x64, 0xff, 0x9b, 0, 0, 0, 0, 0, 0, 0, 0};
    if (std::equal(nat64, nat64 + 12, b.c))
        return QHostAddress((quint32(b[12]) << 24) | (quint32(b[13]) << 16) | (quint32(b[14]) << 8) | quint32(b[15]));
    if (b[0] == 0x20 && b[1] == 0x02)
        return QHostAddress((quint32(b[2]) << 24) | (quint32(b[3]) << 16) | (quint32(b[4]) << 8) | quint32(b[5]));
    return std::nullopt;
}

// Private, carrier-grade NAT, link-local, unique-local, unspecified, multicast and other special-purpose literals are never
// remote providers.
bool isNonPublicLiteral(const QHostAddress& a) {
    if (a.isNull()) return false;
    if (const auto v4 = carriedIPv4(a)) return isNonPublicLiteral(*v4) || v4->isLoopback();  // MG-4072: judged by what it carries
    if (a.protocol() == QAbstractSocket::IPv6Protocol && (a.toIPv6Address()[0] == 0xfe) && ((a.toIPv6Address()[1] & 0xc0) == 0xc0))
        return true;  // MG-4072: fec0::/10, deprecated site-local (RFC 3879)
    if (a.isLinkLocal() || a.isUniqueLocalUnicast() || a.isMulticast() || a.isPrivateUse()) return true;
    if (a == QHostAddress(QHostAddress::AnyIPv4) || a == QHostAddress(QHostAddress::AnyIPv6)) return true;
    if (a.protocol() == QAbstractSocket::IPv4Protocol) {
        const quint32 v = a.toIPv4Address();
        if ((v >> 24) == 10 || (v >> 20) == 0xAC1 || (v >> 16) == 0xC0A8) return true;  // 10/8, 172.16/12, 192.168/16
        if ((v >> 22) == (0x64400000u >> 22)) return true;                              // 100.64/10
        if ((v >> 16) == 0xA9FE) return true;                                           // 169.254/16
        if ((v >> 24) == 0) return true;                                                // 0/8 "this network" (MG-4072)
        if ((v >> 8) == (0xC0000000u >> 8)) return true;                                // 192.0.0.0/24 (MG-4072)
        if ((v >> 17) == (0xC6120000u >> 17)) return true;                              // 198.18/15 benchmarking (MG-4072)
        if ((v >> 28) == 0xF) return true;                                              // 240/4 and 255.255.255.255 (MG-4072)
    }
    return false;
}

// MG-170: the ranges a local profile may approve (RFC 1918 and IPv6 unique-local only).
bool isPrivateLanLiteral(const QHostAddress& a) {
    if (a.protocol() == QAbstractSocket::IPv4Protocol) {
        const quint32 v = a.toIPv4Address();
        return (v >> 24) == 10 || (v >> 20) == 0xAC1 || (v >> 16) == 0xC0A8;
    }
    return a.protocol() == QAbstractSocket::IPv6Protocol && !isMappedV4(a) && a.isUniqueLocalUnicast();
}

// The host exactly as written in the URL (lower-case, brackets and trailing dot removed).
QString rawHostOf(const QString& raw) {
    static const QRegularExpression re(QStringLiteral(R"(^[A-Za-z][A-Za-z0-9+.\-]*://(?:[^@/?#]*@)?(\[[^\]]*\]|[^:/?#]*))"));
    const auto m = re.match(raw);
    QString h = m.hasMatch() ? m.captured(1) : QString();
    if (h.startsWith('[') && h.endsWith(']')) h = h.mid(1, h.size() - 2);
    return normaliseHost(h);
}
}  // namespace

bool isNonPublicAddress(const QHostAddress& a) { return a.isLoopback() || isMappedV4(a) || isNonPublicLiteral(a); }

const std::vector<AllowlistEntry>& knownProviderEntries() {
    static const std::vector<AllowlistEntry> k = {{"api.anthropic.com", 443, "Anthropic API (official)", true}};
    return k;
}

QString networkModeName(NetworkMode m) {
    switch (m) {
        case NetworkMode::LocalOnly: return "local";
        case NetworkMode::ApprovedRemote: return "remote";
        default: return "offline";
    }
}

QString hostAndPort(const QString& url) {
    QUrl u(url);
    u.setUserInfo(QString());
    return u.authority();
}

PolicyDecision evaluateEndpoint(const QString& raw, const NetworkSettings& s) {
    if (raw.size() > kMaxEndpointUrlLength) return refuse("net.too_long", QString("endpoint URL longer than %1 characters").arg(kMaxEndpointUrlLength));
    const QUrl u(raw, QUrl::StrictMode);
    if (raw.isEmpty() || !u.isValid() || u.host().isEmpty()) return refuse("net.bad_url", "endpoint URL is empty or invalid");
    const QString scheme = u.scheme().toLower();
    if (scheme != "http" && scheme != "https") return refuse("net.scheme", "only http(s) endpoints are supported");
    if (s.mode == NetworkMode::Offline)
        return refuse("net.offline", s.modeLost ? networkModeLostText()  // MG-4379
                                                : QStringLiteral("the network mode is Offline or was not chosen yet; choose a network mode in the Models panel"));
    if (!u.userInfo().isEmpty()) return refuse("net.userinfo", "credentials in the URL are not allowed");
    const QString host = aceHost(u.host());
    const QString written = rawHostOf(raw);
    // MG-170: IP literals must be written canonically (no integer, hex, octal, short or padded forms) and IPv4
    // addresses embedded in IPv6 are refused, so no spelling of an address can surprise the policy.
    QHostAddress lit;
    const bool isLiteral = lit.setAddress(host);
    if (isLiteral) {
        if (written != host) return refuse("net.noncanonical_address", "IP addresses must be written in their canonical form");
        if (isMappedV4(lit)) return refuse("net.mapped_address", "IPv4-mapped IPv6 addresses are not allowed");
    } else if (written.contains('%')) {
        return refuse("net.bad_url", "percent-encoded host names are not allowed");
    }
    // MG-1358: public relay and tunnel hosts (the MG-660 list) forward requests to a computer nobody can see; refused in
    // every mode, before the loopback, profile and allowlist rules, even when the person allowlisted them.
    if (!isLiteral) {
        const auto relay = mg::ai::auditHosts({host.toStdString()});
        if (!relay.empty())
            return refuse("net.relay_endpoint", QString::fromStdString(relay.front().text));
    }
    if (isLoopbackHost(host)) return {true, "net.ok_loopback", "loopback endpoint on this machine", u};
    const int port = u.port(scheme == "https" ? 443 : 80);
    // MG-170: a private-network endpoint is allowed only when the user approved exactly this address and port.
    if (isLiteral && isPrivateLanLiteral(lit)) {
        for (const auto& p : s.localProfiles)
            if (normaliseHost(p.host) == host && p.port == port)
                return {true, "net.ok_local_profile", "approved local-network profile (" + p.label + ")", u};
    }
    if (s.mode == NetworkMode::LocalOnly)
        return refuse("net.local_only", "local-only mode accepts loopback endpoints (127.0.0.1, ::1 or localhost) and approved local-network profiles only");
    // Approved-remote: HTTPS to an exactly allowlisted host and port; no private or special-purpose IP literals.
    if (scheme != "https") return refuse("net.scheme", "remote providers require HTTPS");
    if (isLiteral && isNonPublicLiteral(lit)) return refuse("net.private_address", "private, link-local or special-purpose addresses are not allowed for remote providers");
    bool hostListed = false;
    for (const auto& e : s.allowlist) {
        if (aceHost(e.host) != host) continue;
        hostListed = true;
        if (e.port == port) return {true, "net.ok_allowlisted", "allowlisted HTTPS provider (" + e.label + ")", u};
    }
    if (hostListed) return refuse("net.port", QString("port %1 is not allowlisted for %2").arg(port).arg(host));
    return refuse("net.not_allowlisted", "host '" + host + "' is not in your provider allowlist");
}

HostResolver systemHostResolver() {
    return [](const QString& host) {
        detail::countHostLookup();  // MG-292
        return QHostInfo::fromName(host).addresses();
    };
}

bool requestGoesDirect(const PolicyDecision& d) {
    return d.allowed && (d.code == QLatin1String("net.ok_loopback") || d.code == QLatin1String("net.ok_local_profile"));
}

PolicyDecision checkResolvedAddresses(const PolicyDecision& d, const QList<QHostAddress>& addresses) {
    if (!d.allowed) return d;
    QHostAddress lit;
    if (lit.setAddress(d.url.host())) return d;  // literal: nothing to resolve
    if (addresses.isEmpty()) return refuse("net.dns_failed", "the host name could not be resolved");
    const bool loopbackName = d.code == "net.ok_loopback";
    for (const auto& a : addresses) {
        const bool bad = loopbackName ? !a.isLoopback() || isMappedV4(a) : isNonPublicAddress(a);
        if (bad)
            return refuse("net.resolved_private", loopbackName ? QStringLiteral("a loopback name resolved to an address outside this machine")
                                                                : QStringLiteral("the host name resolved to a private or special-purpose address"));
    }
    return d;
}

NetworkSettings loadNetworkSettings(QSettings& st) {
    NetworkSettings n;
    n.modeLost = networkModeLost(st);
    NetworkSettings nothing;  // lists that cannot be read: Offline, no hosts
    nothing.modeLost = n.modeLost;
    const QString mode = n.modeLost ? QString() : st.value("network/mode").toString();
    if (mode == "local") n.mode = NetworkMode::LocalOnly;
    else if (mode == "remote") n.mode = NetworkMode::ApprovedRemote;
    const QByteArray raw = st.value("network/allowlist").toString().toUtf8();
    if (!raw.isEmpty()) {
        QJsonParseError pe;
        const auto doc = QJsonDocument::fromJson(raw, &pe);
        if (pe.error != QJsonParseError::NoError || !doc.isArray()) return nothing;
        for (const auto& v : doc.array()) {
            const auto o = v.toObject();
            AllowlistEntry e{normaliseHost(o["host"].toString()), o["port"].toInt(443), o["label"].toString(), o["known"].toBool()};
            if (e.host.isEmpty() || e.port < 1 || e.port > 65535) return nothing;
            n.allowlist.push_back(e);
        }
    }
    const QByteArray rawProfiles = st.value("network/localProfiles").toString().toUtf8();
    if (!rawProfiles.isEmpty()) {
        QJsonParseError pe;
        const auto doc = QJsonDocument::fromJson(rawProfiles, &pe);
        if (pe.error != QJsonParseError::NoError || !doc.isArray()) return nothing;
        for (const auto& v : doc.array()) {
            const auto o = v.toObject();
            LocalProfile p{normaliseHost(o["host"].toString()), o["port"].toInt(0), o["label"].toString()};
            if (p.host.isEmpty() || p.port < 1 || p.port > 65535) return nothing;
            n.localProfiles.push_back(p);
        }
    }
    return n;
}

bool networkModeStored(QSettings& st) { return st.contains("network/mode") || networkModeLost(st); }

bool networkModeLost(QSettings& st) {
    if (st.status() != QSettings::NoError || settingsTextDamaged(st) || st.contains(kModeLostKey)) return true;
    if (!st.contains("network/mode")) return st.contains(kModeChosenKey) || storedRecord(st).contains(kStoredMode);
    const QString mode = st.value("network/mode").toString();
    return mode != "offline" && mode != "local" && mode != "remote";
}

QString networkModeLostText() {
    return QStringLiteral("the stored network mode cannot be read, so it counts as Offline until you choose it again in Models > Network mode");
}

void markChosenNetworkMode(QSettings& st) {
    if (settingsLeftAlone() || !st.contains("network/mode") || networkModeLost(st)) return;
    recordStored(st, {kStoredMode});
    st.setValue(kModeChosenKey, true);
}

void saveNetworkLists(QSettings& st, const NetworkSettings& n) {
    QJsonArray arr;
    for (const auto& e : n.allowlist)
        arr.append(QJsonObject{{"host", normaliseHost(e.host)}, {"port", e.port}, {"label", e.label}, {"known", e.known}});
    QJsonArray profiles;
    for (const auto& p : n.localProfiles) profiles.append(QJsonObject{{"host", normaliseHost(p.host)}, {"port", p.port}, {"label", p.label}});
    st.setValue("network/allowlist", QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Compact)));
    st.setValue("network/localProfiles", QString::fromUtf8(QJsonDocument(profiles).toJson(QJsonDocument::Compact)));
}

void saveNetworkSettings(QSettings& st, const NetworkSettings& n) {
    if (!n.modeLost || n.mode != NetworkMode::Offline) {
        recordStored(st, {kStoredMode});  // before the mode itself: a stop between the two reads strictly
        st.setValue("network/mode", networkModeName(n.mode));
        st.setValue(kModeChosenKey, true);
        st.remove(kModeLostKey);
    }
    saveNetworkLists(st, n);
}

bool isPrivateLanHost(const QString& url) {
    const QUrl u(url, QUrl::StrictMode);
    if (!u.isValid() || u.host().isEmpty()) return false;
    const QString host = normaliseHost(u.host());
    QHostAddress lit;
    if (!lit.setAddress(host) || rawHostOf(url) != host) return false;  // canonical literals only
    return isPrivateLanLiteral(lit);
}

bool sameOrigin(const QString& a, const QString& b) {
    const QUrl ua(a), ub(b);
    if (!ua.isValid() || !ub.isValid()) return false;
    const QString sa = ua.scheme().toLower(), sb = ub.scheme().toLower();
    if (sa.isEmpty() || sa != sb) return false;
    const QString ha = normaliseHost(ua.host()), hb = normaliseHost(ub.host());
    if (ha.isEmpty() || ha != hb) return false;
    const int dp = sa == "https" ? 443 : 80;
    return ua.port(dp) == ub.port(dp);
}

NetworkSettingsSource perUserNetworkSettingsSource(QString settingsFile) {
    return [settingsFile]() -> std::optional<NetworkSettings> {
        std::unique_ptr<QSettings> st = openUserSettings(settingsFile);
        if (networkModeLost(*st)) return std::nullopt;  // MG-4379: also a mode that was lost or makes no sense
        return loadNetworkSettings(*st);
    };
}

NetworkSettingsSource offlineStopsSource(QString settingsFile, NetworkSettings setup) {
    return offlineStopsSource(
        [settingsFile] { return openUserSettings(settingsFile); }, std::move(setup));
}
NetworkSettingsSource offlineStopsSource(std::function<std::unique_ptr<QSettings>()> open, NetworkSettings setup) {
    return [open = std::move(open), setup = std::move(setup)]() -> std::optional<NetworkSettings> {
        const std::unique_ptr<QSettings> st = open();
        if (networkModeLost(*st)) return std::nullopt;
        if (networkModeStored(*st) && loadNetworkSettings(*st).mode == NetworkMode::Offline) return NetworkSettings{};
        return setup;
    };
}

PolicyDecision evaluateAtSendTime(const QString& url, const NetworkSettings& setup, const NetworkSettingsSource& live) {
    PolicyDecision s = evaluateEndpoint(url, setup);
    if (!s.allowed || !live) return s;
    const auto read = live();
    const NetworkSettings now = read.value_or(NetworkSettings{});
    PolicyDecision l = evaluateEndpoint(url, now);
    if (l.allowed) return s;
    l.reason += read ? QStringLiteral(" (network settings changed after the work started)") : QStringLiteral(" (%1)").arg(networkModeLostText());
    l.toolTime = true;
    return l;
}

}  // namespace mg::qt
