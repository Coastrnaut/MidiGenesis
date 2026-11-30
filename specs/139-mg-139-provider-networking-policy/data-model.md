# Data model: MG-139
- **NetworkMode**: Offline (default) | LocalOnly | ApprovedRemote; persisted as "offline" | "local" | "remote".
- **AllowlistEntry**: host (lower-case, no trailing dot, non-empty), port 1..65535 (default 443), label, known (bool).
- **NetworkSettings**: mode + allowlist; persisted in QSettings `network/mode`, `network/allowlist` (JSON array); invalid stored values → Offline/empty.
- **PolicyDecision**: allowed, code (`net.offline`, `net.local_only`, `net.bad_url`, `net.scheme`, `net.userinfo`, `net.not_allowlisted`, `net.port`, `net.private_address`, `net.too_long`, `net.ok_loopback`, `net.ok_allowlisted`), reason, normalised QUrl.
