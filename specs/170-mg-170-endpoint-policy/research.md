# Research: MG-170 Endpoint policy

## R1 Canonical literals

- Decision: compare the host text as written in the URL with the parser-normalised host for IP literals; any difference refuses (`net.noncanonical_address`).
- Rationale: S083 (OWASP SSRF Prevention Cheat Sheet, accessed 2026-11-30) lists alternative IP encodings (decimal, hex, octal, shortened) as bypass vectors; URL parsers normalise them silently, so the policy must see what the user typed.
- Alternatives: re-implement inet_aton parsing (rejected: duplicate logic, easy to get wrong).

## R2 Mapped IPv6 and IDN

- Decision: refuse IPv4-mapped IPv6; compare host names in ACE (punycode) form; refuse percent-encoded names.
- Rationale: S083 deny-list guidance includes mapped addresses; ACE comparison prevents homograph matches.

## R3 Local profiles

- Decision: exact private literal + port, ranges 10/8, 172.16/12, 192.168/16, fc00::/7; persisted JSON under `network/localProfiles`; invalid JSON -> whole settings offline (MG-139 rule).
- Rationale: the feature text requires a "specifically approved local profile"; exact matching keeps the approval narrow.

## R4 Resolution check

- Decision: after policy allows a host name (allowlisted remote or loopback name), resolve with an injectable resolver (default `QHostInfo::fromName`) and refuse if any address is non-public (remote) or non-loopback (loopback name); no answer -> `net.dns_failed`.
- Rationale: S083 "resolve and validate every IP against DNS rebinding".
- Limitation: Qt resolves again when connecting; the window is a recorded residual risk (no IP pinning with TLS SNI in QNetworkAccessManager).

## R5 TLS

- Decision: explicit `QSslConfiguration` with `VerifyPeer` and `TlsV1_2OrLater` on HTTPS requests; no `ignoreSslErrors` anywhere (source scan).
- Rationale: CLAUDE.md "Enforce TLS"; default Qt behaviour already verifies, the explicit configuration makes it test-visible and immune to global default changes.

## R6 Redirects

- Decision: unchanged (ManualRedirectPolicy; 3xx -> `net.redirect`). S084 RFC 9110 §15.4.
