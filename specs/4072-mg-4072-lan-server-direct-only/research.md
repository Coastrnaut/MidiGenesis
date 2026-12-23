# Research: MG-4072

- Decision: the proxy choice is one function in netpolicy, read by the transport line.
  Rationale: the LAN send cannot be made in a test (the live-call guard refuses it, and a direct connect would leave the
  machine), so the transport's choice must be a named function the test can call with the real policy decision.
  Alternatives: a planted LAN target (rejected: the fixed code would really connect to the LAN); a seam in the access
  manager (rejected: more change in llm.cpp than the one line the brief allows).
- Decision: NAT64 64:ff9b::/96 and 6to4 2002::/16 are judged by the carried IPv4 address (RFC 6052 section 2.2: the low 32
  bits for /96; RFC 3056: bits 16-47 for 6to4).
  Rationale: the policy refuses non-public destinations; a public carried address is a public destination.
  Alternatives: refuse both prefixes outright (rejected: would refuse working NAT64 networks for public hosts).
- Decision: the IPv4 ranges follow the IANA special-purpose registry (RFC 6890): 0.0.0.0/8 "this network", 192.0.0.0/24
  protocol assignments, 198.18.0.0/15 benchmarking, 240.0.0.0/4 reserved and 255.255.255.255 broadcast; fec0::/10 is the
  deprecated site-local range (RFC 3879).
  Out of scope (named in the spec): Teredo 2001::/32, local-use NAT64 64:ff9b:1::/48, documentation ranges.
- Decision: MG-1365's ruling ("the default stays 'no proxy' (MG-1196)", 00-RULINGS.md) is extended to approved LAN
  servers only; remote hosts keep this computer's proxy settings. No proxy option is added.
