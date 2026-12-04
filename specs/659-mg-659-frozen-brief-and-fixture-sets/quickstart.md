# Quickstart: Frozen brief and fixture sets

```bash
# self-test (planted defects) then repository mode
python -I tests/r6/fixture_manifest/check_fixture_manifest.py --all
# expected last line: fixture manifest: OK (75 files, set <hash>, 0 recorded runs compared)

# through CTest (configure once after registering the test)
cmake --preset windows-msvc
ctest --preset windows-msvc-release -R "^(governance\.r6_fixture_manifest)"
ctest --preset windows-msvc-release -R "^(governance|docs)\."
```

Using the set in an experiment: read tests/fixtures/r6/manifest.json, record its `set_sha256` as
`fixture_set_sha256` in the result manifest, and state that the briefs and songs are LLM-written plans
(see [contracts/fixture-manifest.md](contracts/fixture-manifest.md)).
