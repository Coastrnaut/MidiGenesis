# Contract: studio host backend route (MG-1341)

```text
studio provider send --provider host:<name> --prompt TEXT [...]      (existing command, new provider form)
studio budget check --provider host:<name> [...]
studio consent record --scope host:<name> --i-agree
studio provider list                                                (gains a `host` class row)
```

Order of a host-route send (exit codes of the existing provider table, docs/cli/README.md):

1. Name check: `<name>` 1..64 of [A-Za-z0-9._-], else `studio.usage.provider` (2).
2. Host lookup: no `providerClient`, an unknown name, or a client that fails → `studio.provider.host_unavailable` (7).
   Nothing contacted.
3. Label: client declares live and its provider is a mock → `studio.provider.label_mismatch` (7). Nothing sent.
4. Price: no declared worst-case cost → `studio.provider.price_unknown` (9). Nothing sent.
5. Consent for scope `host:<name>` → else `studio.consent.required` (8). Nothing sent.
6. Budget reservation (9), one call, settle; a failure exits 10 and is never retried, resent or switched.

The one-argument resolver used by every other studio and MCP command answers any `host:` spec with
`studio.provider.host_unavailable` (7).

`studio consent record --scope host:<name>` succeeds only while the running host supplies `<name>`; otherwise
`studio.provider.host_unavailable` (7) and nothing is recorded.

Manifest additions on the host route: data-model.md. `provider list` row: class `host`, available true only when the
host supplies at least one backend, default false, is_mock "per backend", consent scope `host:<name>`.

No command-line parameter skips step 5.
