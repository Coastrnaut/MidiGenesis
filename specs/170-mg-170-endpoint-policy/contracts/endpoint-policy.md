# Contract: endpoint policy additions (MG-170)

```cpp
namespace mg::qt {
struct LocalProfile { QString host; int port = 0; QString label; };
// NetworkSettings gains: std::vector<LocalProfile> localProfiles;
using HostResolver = std::function<QList<QHostAddress>(const QString& host)>;
HostResolver systemHostResolver();                         // QHostInfo::fromName, blocking
bool isNonPublicAddress(const QHostAddress& a);            // loopback, private, CGNAT, link-local, ULA, multicast, unspecified, mapped
PolicyDecision checkResolvedAddresses(const PolicyDecision& allowed, const QList<QHostAddress>& addrs);
// llm.h
// GuardedHttpRequest gains: HostResolver resolver;        // empty -> systemHostResolver()
QSslConfiguration providerTlsConfiguration();               // VerifyPeer, TlsV1_2OrLater
}
```

Order in `guardedPostJson`: evaluateEndpoint -> (host name only) resolve + checkResolvedAddresses ->
build request with TLS configuration -> post. A refusal at any step creates no network object other
than the resolver lookup for an already-approved name.

`checkResolvedAddresses` semantics: literal host -> input decision unchanged; `net.ok_loopback` name ->
every address loopback else `net.resolved_private`; other allowed name -> every address public else
`net.resolved_private`; empty list -> `net.dns_failed`; refused input -> unchanged.
