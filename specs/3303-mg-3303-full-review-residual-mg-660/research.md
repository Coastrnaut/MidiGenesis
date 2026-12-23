# Research: MG-3303

## R1 Which tokens mark a network object?
- Decision: `QNetworkAccessManager`, `QTcpSocket`, `QSslSocket`, `QUdpSocket`, `QTcpServer`, `QWebSocket`, `QDnsLookup`,
  `QHostInfo`, `WinHttpOpen`, `InternetOpen`, `curl_easy_init`, `WSAStartup`, `getaddrinfo`.
- Rationale: covers Qt networking, the Windows HTTP stacks and raw sockets/lookups. Comment lines (first non-space
  characters `//` or `*`) are skipped.
- Alternatives: compiler-level link check of Qt6Network users (rejected: the GUI links Qt Network through mg_qt).

## R2 How is "never follows redirects" proven?
- Decision: in `src/qt/llm.cpp`, the count of manager constructions (`QNetworkAccessManager ` followed by a name, not in
  an include or comment) equals the count of `setRedirectPolicy(QNetworkRequest::ManualRedirectPolicy)`; and no product
  file names `NoLessSafeRedirectPolicy`, `SameOriginRedirectPolicy`, `UserVerifiedRedirectPolicy` or
  `FollowRedirectsAttribute`.
- Rationale: one manager today (line ~343); a second manager without the setting breaks the count.

## R3 Path tests
- Decision: reuse MockHttpServer; GET uses `method="GET"` on http loopback (the one-attempt socket path), POST plain, and
  POST with `onChunk` set (streaming). Each gets 301/302/307/308 with a Location to a second fake server.
- Relay: url `https://team.ngrok.io/...` (and `http://x.ngrok-free.app/...` for the plain GET) with a counting resolver;
  refused `net.relay_endpoint`, 0 lookups, `requestLeft` false.

## R4 Out of scope
- The Claude Code program route (`src/qt/claude_cli.cpp`) starts a separate program that makes its own connections; it
  is announced as such (MG-3799 "not counted") and not covered; it creates no network object in the product, so the
  census does not list it.
