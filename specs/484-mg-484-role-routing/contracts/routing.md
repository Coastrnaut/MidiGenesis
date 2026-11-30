# Contract: include/midigenesis/orchestration/routing.h

See [plan.md](../plan.md#design) for the C++ declarations.

Guarantees:
1. `select` precedence: task > role > default. Offline-only roles always resolve offline.
2. `dispatch` sends at most one request, and only to `lookup(profile)` for the resolved profile, with `req.model = profile.model`.
3. Missing, unavailable or no-provider cases send nothing and fail with the codes in plan.md. Nothing is substituted.
4. Every dispatch appends exactly one `DispatchRecord`.
5. No Qt, no network, no provider construction.

Qt adapter additions (`include/midigenesis/qt/provider_profiles.h`): `mg::orch::RoutingTable loadRoutingTable(QSettings&)`, `void saveRoutingTable(QSettings&, const mg::orch::RoutingTable&)`.
