# Research: Tool-result redaction and loopback-bind check (MG-660)

## R1 What still leaks from tool answers
- Decision: extend the shared `redactText` with JSON credential fields and four third-party key formats, and redact
  string values of earlier tool-call inputs.
- Rationale: MG-611 (926478c7) already redacts and caps tool answers, but the `api_key\s*[=:]` pattern does not match
  JSON (`"api_key": "..."`, the quote sits between name and colon), `sk-` keys other than `sk-ant-` are not covered, and
  tool-call inputs only get track-name aliasing.
- Alternatives: a separate tool-answer redactor (rejected: two paths drift; the spec requires the same path).

## R2 Bare `token` field
- Decision: not treated as a credential.
- Rationale: product tool answers use `token` for revision and snapshot tokens the model must echo back; redacting
  them would break stale-revision checks without any privacy gain. Credential-style names (`access_token` etc.) are covered.

## R3 Where the bind facts come from
- Decision: the caller supplies resolved and listening addresses; the core only classifies.
- Rationale: the core is Qt- and network-free (constitution II); name lookup and the OS connection table are host jobs.
- Alternatives: resolving inside core (rejected: I/O in core, possible outbound DNS query).

## R4 Block or warn
- Decision: warn and require consent (Clarification Q1).

## R5 Relay services
- Decision: fixed suffix table: ngrok.io, ngrok.app, ngrok-free.app, ngrok.dev, ngrok-free.dev, trycloudflare.com,
  loca.lt, localtunnel.me, serveo.net, serveousercontent.com, localhost.run, lhr.life, lhr.rocks, pagekite.me, ts.net
  (Tailscale Funnel), tunnelmole.net, loclx.io, localxpose.io, devtunnels.ms, bore.pub, telebit.cloud.
- Rationale: these are public forwarding services documented by their operators as exposing a local port to the
  internet; whole-label suffix match avoids false positives (`notngrok.example.com`).
