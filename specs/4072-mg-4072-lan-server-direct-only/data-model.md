# Data model: MG-4072

No stored data changes.

- Policy decision (existing): `allowed`, `code`, `reason`, `url`. Codes that go direct: `net.ok_loopback`,
  `net.ok_local_profile`. Every other allowed code (`net.ok_allowlisted`) uses this computer's proxy settings.
- Address check (existing `isNonPublicLiteral`): true for the ranges in contracts/policy.md; NAT64/6to4 addresses take
  the answer of their carried IPv4 address.
