# Research: MG-1358

## R1 Follow, or judge and refuse?

- Decision: never follow (MG-139 FR-007 unchanged); judge the target only to name it in the refusal.
- Rationale: following an allowlisted redirect would resend the request body (and possibly the key) to a second
  destination the person never configured; "no automatic resend" forbids it.

## R2 Relay hosts: warn or refuse?

- Decision: refuse (`net.relay_endpoint`) in every mode, before the allowlist.
- Rationale: a relay forwards the request to an unseen computer; the privacy rules allow only Claude HTTPS, approved
  compatible HTTPS endpoints and loopback. Conservative option under the security rule.
- Alternatives: warn only (MG-660 today); a separate opt-in setting (not requested; can be a later MG id).

## R3 Matching

- Decision: reuse `mg::ai::auditHosts` (normalised host, whole-label suffix match, the MG-660 list), so the list has one
  home. `notngrok.io` does not match `ngrok.io`.

## R4 Relative Location

- Decision: `QUrl::resolved` against the request URL, then the normal evaluation (an unparsable target gives
  `net.bad_url`).
