#pragma once
// Provider networking policy (MG-139, hardened by MG-170). Lives in the optional Qt service layer; the
// composition core has no networking. Offline is the default and refuses every request before any connection
// is attempted. evaluateEndpoint() is pure: no DNS lookups and no I/O. Host-name resolution checks
// (checkResolvedAddresses) run only in the guarded transport, after the policy already admitted the endpoint.
#include <QHostAddress>
#include <QList>
#include <QString>
#include <QByteArray>
#include <QUrl>
#include <functional>
#include <memory>
#include <optional>
#include <vector>

#include "midigenesis/ai/provider.h"

class QSettings;

namespace mg::qt {

enum class NetworkMode { Offline, LocalOnly, ApprovedRemote };

struct AllowlistEntry {
    QString host;     // lower-case, no trailing dot
    int port = 443;   // effective HTTPS port
    QString label;
    bool known = false;  // offered by MidiGenesis (e.g. the official Anthropic API); inactive until added
};

// MG-170: an explicitly approved private-network endpoint (e.g. LM Studio on another computer in the studio).
// Applies only to canonical IP literals in 10/8, 172.16/12, 192.168/16 or fc00::/7, exact host and port.
struct LocalProfile {
    QString host;
    int port = 0;
    QString label;
};

struct NetworkSettings {
    NetworkMode mode = NetworkMode::Offline;
    std::vector<AllowlistEntry> allowlist;    // explicit user allowlist (approved-remote mode only)
    std::vector<LocalProfile> localProfiles;  // MG-170: explicit private-network approvals (local and remote modes)
};

struct PolicyDecision {
    bool allowed = false;
    QString code;    // net.offline, net.local_only, net.bad_url, net.too_long, net.scheme, net.userinfo,
                     // net.not_allowlisted, net.port, net.private_address, net.ok_loopback, net.ok_allowlisted,
                     // MG-170: net.noncanonical_address, net.mapped_address, net.ok_local_profile,
                     //         net.resolved_private, net.dns_failed; MG-1358: net.relay_endpoint
    QString reason;  // human-readable
    QUrl url;        // normalised URL when allowed
    // MG-2335: true only when the settings the work started with allowed the request and the person's current
    // settings refused it (a tool-time refusal); the code is then the live code and nothing is sent.
    bool toolTime = false;
};

inline constexpr int kMaxEndpointUrlLength = 2048;

PolicyDecision evaluateEndpoint(const QString& url, const NetworkSettings& settings);
// "host:port" of an address for names and messages; a user name or password typed into it is left out (MG-1228).
QString hostAndPort(const QString& url);
const std::vector<AllowlistEntry>& knownProviderEntries();
QString networkModeName(NetworkMode m);  // "offline" | "local" | "remote"

// MG-170: resolution checks against DNS rebinding / SSRF.
using HostResolver = std::function<QList<QHostAddress>(const QString& host)>;
// MG-171: answers "has the user affirmatively allowed this destination, provider and model?" (see consent.h).
// An empty check means no consent: remote providers refuse with consent_required and send nothing.
using ConsentCheck = std::function<bool()>;
// MG-487: called by both adapters with the exact body bytes and URL immediately before transmission; a returned
// failure is returned to the caller and nothing is sent. Empty = no payload binding.
using PayloadGate = std::function<std::optional<mg::ai::ProviderFailure>(const QByteArray& body, const QString& url)>;
HostResolver systemHostResolver();               // blocking OS lookup
bool isNonPublicAddress(const QHostAddress& a);  // loopback, private, CGNAT, link-local, ULA, multicast, unspecified, mapped
// For an allowed decision whose host is a name: every resolved address must be loopback (loopback names) or
// public (allowlisted names); an empty list fails. Literal hosts and refused decisions are returned unchanged.
PolicyDecision checkResolvedAddresses(const PolicyDecision& allowed, const QList<QHostAddress>& addresses);
// MG-4072: whether an admitted request goes to its endpoint directly, never through a system or application proxy: this
// computer (net.ok_loopback, MG-1196) and the LAN servers the person approved by address (net.ok_local_profile). Approved
// remote hosts keep this computer's proxy settings (MG-1365 ruling: the default stays "no proxy" here; no proxy option).
bool requestGoesDirect(const PolicyDecision& decision);

// Per-user persistence under network/mode, network/allowlist and network/localProfiles. Invalid or missing
// values -> Offline, empty.
NetworkSettings loadNetworkSettings(QSettings& s);
void saveNetworkSettings(QSettings& s, const NetworkSettings& n);
// MG-4110: whether the person ever stored a network mode (network/mode present; a damaged value counts as stored).
bool networkModeStored(QSettings& s);
// MG-4110: stores only the allowlist and the LAN servers, never the mode (used while no mode was chosen).
void saveNetworkLists(QSettings& s, const NetworkSettings& n);

// MG-2335: the person's current network settings, read again before every request.
// An empty function means no live check (the old route: only the settings the work started with are judged).
// std::nullopt means the settings could not be read; it is judged as NetworkSettings{} (offline, empty).
using NetworkSettingsSource = std::function<std::optional<NetworkSettings>()>;
// Opens the per-user settings (or the given INI file) afresh on every call and reads only network/*; nullopt when
// they cannot be read.
NetworkSettingsSource perUserNetworkSettingsSource(QString settingsFile = {});
// Judged at send time, in every round of a tool loop: the set-up decision first (a refusal is returned unchanged,
// so a wider live setting never widens a running session); with no source, the set-up decision; otherwise the live
// settings are read once and a live refusal is returned with its own code, the reason suffix
// " (network settings changed after the work started)" and toolTime = true; when both allow, the set-up decision.
// No lookup and no I/O apart from calling `live` once.
// MG-4227: for requests whose own setting does not come from the person's settings (the Claude key check of MG-587, which
// admits only the official origin before any mode is chosen): an explicitly stored Offline (or settings that cannot be read)
// stops them, before or while they run; any other stored mode, or none stored, leaves `setup` as it is.
NetworkSettingsSource offlineStopsSource(QString settingsFile, NetworkSettings setup);
// The same for a program that is not the studio (the command line) and opens the studio's settings itself.
NetworkSettingsSource offlineStopsSource(std::function<std::unique_ptr<QSettings>()> open, NetworkSettings setup);
PolicyDecision evaluateAtSendTime(const QString& url, const NetworkSettings& setup, const NetworkSettingsSource& live);

// MG-2334: true only for a canonical IP literal host in 10/8, 172.16/12, 192.168/16 or fc00::/7 (the local-profile
// ranges); no lookup.
bool isPrivateLanHost(const QString& url);
// MG-2334: same scheme (case ignored), host (lower case, no trailing dot or brackets) and effective port (80/443 by
// default); path, query and user info are ignored.
bool sameOrigin(const QString& a, const QString& b);

// MG-2335: the person's current network settings, read again before every request.
// An empty function means no live check (the old route: only the settings the work started with are judged).
// std::nullopt means the settings could not be read; it is judged as NetworkSettings{} (offline, empty).
using NetworkSettingsSource = std::function<std::optional<NetworkSettings>()>;
// Opens the per-user settings (or the given INI file) afresh on every call and reads only network/*; nullopt when
// they cannot be read.
NetworkSettingsSource perUserNetworkSettingsSource(QString settingsFile = {});
// Judged at send time, in every round of a tool loop: the set-up decision first (a refusal is returned unchanged,
// so a wider live setting never widens a running session); with no source, the set-up decision; otherwise the live
// settings are read once and a live refusal is returned with its own code, the reason suffix
// " (network settings changed after the work started)" and toolTime = true; when both allow, the set-up decision.
// No lookup and no I/O apart from calling `live` once.
PolicyDecision evaluateAtSendTime(const QString& url, const NetworkSettings& setup, const NetworkSettingsSource& live);

}  // namespace mg::qt
