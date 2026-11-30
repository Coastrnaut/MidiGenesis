# Data Model: MG-170 Endpoint policy

| Entity | Fields | Rules |
|---|---|---|
| LocalProfile | host (canonical IP literal), port (1..65535), label | applies only to 10/8, 172.16/12, 192.168/16, fc00::/7 literals; exact host and port |
| NetworkSettings | mode, allowlist, localProfiles (new) | persisted `network/localProfiles` JSON array; invalid -> Offline/empty |
| HostResolver | `std::function<QList<QHostAddress>(const QString&)>` | default system resolver; injected in tests |
| PolicyDecision codes (new) | net.noncanonical_address, net.mapped_address, net.ok_local_profile, net.resolved_private, net.dns_failed | added to existing MG-139 codes |
