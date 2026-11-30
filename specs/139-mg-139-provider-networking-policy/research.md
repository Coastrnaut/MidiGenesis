# Research: MG-139

## Default mode
- **Decision**: Offline by default; LocalOnly and ApprovedRemote only by explicit user selection.
- **Rationale**: constitution II/III and autocreator section 2 ("Offline is default and must produce zero outbound connections").

## Host matching
- **Decision**: exact, case-insensitive host match after stripping one trailing dot; effective port = explicit port or scheme default; no wildcards, no suffix matching.
- **Rationale**: prevents lookalike hosts (`api.anthropic.com.evil.example`); wildcard support is not needed.

## IP literals
- **Decision**: classify with QHostAddress: loopback → loopback rules; private (10/8, 172.16/12, 192.168/16), link-local (169.254/16, fe80::/10), unique-local (fc00::/7), unspecified, multicast, CGNAT 100.64/10 → always refused for remote providers in this feature; other public literals only if allowlisted. DNS-based SSRF checks are MG-170.

## Known provider entry
- **Decision**: `api.anthropic.com:443` labelled "Anthropic API (official)", `known=true`, not active until added to the user allowlist. Source: Anthropic API docs (base URL https://api.anthropic.com); verified again in MG-168.
