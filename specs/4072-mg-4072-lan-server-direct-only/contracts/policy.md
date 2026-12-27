# Contract: proxy choice and non-public ranges (MG-4072)

## Proxy choice

| Decision code | Proxy |
|---|---|
| `net.ok_loopback` | none (direct), unchanged (MG-1196) |
| `net.ok_local_profile` | none (direct), new |
| `net.ok_allowlisted` | this computer's proxy settings, unchanged (MG-1365 ruling) |

## Non-public ranges added

| Range | Literal remote host | Resolved name |
|---|---|---|
| 0.0.0.0/8 | `net.private_address` | `net.resolved_private` |
| 192.0.0.0/24 | same | same |
| 198.18.0.0/15 | same | same |
| 240.0.0.0/4 and 255.255.255.255 | same | same |
| fec0::/10 | same | same |
| 64:ff9b::/96 carrying a non-public IPv4 | same | same |
| 2002::/16 carrying a non-public IPv4 | same | same |

64:ff9b::/96 and 2002::/16 carrying a public IPv4 address are judged as that address (allowed by this check).
