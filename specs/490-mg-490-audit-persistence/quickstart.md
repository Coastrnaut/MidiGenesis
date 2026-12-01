# Quickstart: MG-490 validation

1. `ctest --preset windows-msvc-release -R core.provider_audit_standalone` - append/link/validation/no-text checks
   and the decorator with a mock provider.
2. `ctest --preset windows-msvc-release -R test_provider_audit_sqlite` - reopen keeps entries; lookup by the score
   blob of a committed revision returns the entry and the blob re-hashes to it; candidate link on a raw-seeded
   candidate row; database bytes contain no prompt marker.
3. `ctest --preset windows-msvc-release -R "workspace_schema|workspace_sqlite|test_provider_factory"`.
4. Core-only: `ctest --preset windows-msvc-core-debug -R provider_audit`.

Mock providers only; nothing is sent anywhere.
