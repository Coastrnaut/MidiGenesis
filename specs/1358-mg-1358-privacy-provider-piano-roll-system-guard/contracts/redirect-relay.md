# Contract: redirect targets and relay hosts (MG-1358)

`evaluateEndpoint(url, settings)`:

- After the URL validity, scheme, offline and user-info checks, a host on the relay list returns
  `{allowed: false, code: "net.relay_endpoint", reason: "... relay service <name> ..."}` in every mode, whatever the
  allowlist says.

`guardedPostJson(request, cancel)` on a 3xx answer:

- `redirectTarget` = host of `Location` resolved against the request URL; `redirectDecision = evaluateEndpoint(target,
  request.network)` (no DNS lookup, no connection).

`transportFailure(result)` for 3xx: kind PolicyRefused, code `net.redirect`, message
`HTTP <status> redirect to <host> refused (<decision code>); redirects are never followed` (target part omitted when
there is no target).

Test of record: `backlog.cap_0072.ac01_enforce_host_allowlist_redirect` (`mg_qt_tests test_redirect_allowlist`).
