# Quickstart: MG-917

Prerequisite: Release build (agent preset `agent-ninja-release`, outputs in build/windows-msvc-ninja/Release).

```sh
B=build/windows-msvc-ninja/Release
$B/midigenesis_studio_core studio smf dump --input tests/fixtures/r7/smf/reference.mid --notes --maps --json
$B/midigenesis_studio_core studio smf diff --a tests/fixtures/r7/smf/reference.mid --b tests/fixtures/r7/smf/reference.reimport.mid --what notes --json
$B/midigenesis_studio_core studio smf write --from dump.json --out out.mid --json
ctest --preset agent-ninja-release -R "^(core\.r7_smf_dump|cli\.r7_smf|core\.r7_smf_write|cli\.r7_smf_write)$"
```

Expected: dump equals the pinned smf.py JSON; diff outcome `identical` or the pinned e07 counts; write sha256 equals
the pinned Python sha256; the four tests pass. See [contracts/smf-cli.md](contracts/smf-cli.md) and
[equivalence.md](equivalence.md).
