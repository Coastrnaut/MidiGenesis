# MG-684 (R6-062) evidence: machine-readable command catalog

- Revision: a12def5473b9b9f814d09174761b6c30a52d0ac6 (branch feat/mg-684-command-catalog, main merged at abd0ade18e902588beab952a82a6fe7f6f22c9c3)
- Slot: .claude/worktrees/slot-3; preset windows-msvc-release; offline, 0 USD; paths redacted to <slot> / %USERPROFILE%.

| Step | Command | Exit | Log | sha256 |
|------|---------|------|-----|--------|
| Count check | ctest --preset windows-msvc-release -N -R "^(core\.r6_studio_catalog_schema\|cli\.r6_studio_help_json\|governance\.r6_studio_catalog_docs\|governance\.r6_studio_catalog_covers_entries\|cli\.r6_studio_catalog_sufficiency)" | 0 | Total Tests: 5 | - |
| Named tests | ctest --preset windows-msvc-release -R <same regex> -j 8 --timeout 900 -V | 0 | named-tests.log (5/5) | 837571f6b8326853565bbb7cac64b545f3092eaa2da8acbe7170432351d106ff |
| Full Release suite | cmake -DMODE=try -P cmake/build_token.cmake -- cmd /c "start /belownormal /wait /b ctest --preset windows-msvc-release -j 8 --timeout 900" | 0 | full-ctest.log (1324/1324; 2 skipped by design: musicxml_xsd without libxml2) | 255db6985813b0f7a40bac30f49c6c04e3e37ede8a44b07b5b544a05de07f42f |
| Help JSON golden | midigenesis_ws studio --help --json (cli.r6_studio_help_json) | 0 | help-ws.json | 8a7915ab1c43c77f1d6b135ca6a3ceb2d73ffa40ae10b6697ed2ad96a562bcc9 |
| Coverage report | governance.r6_studio_catalog_covers_entries | 0 | covers-report.txt (42 entries, 226 sections, 191 refs, 176 planned, 0 defects) | a3a9b7960b53bb44505edd8724d860a4c89d6c54f6406165cf394502b31cb2e1 |
| Core-release build/tests | skipped (B6, gate covers) | - | - | - |

Sufficiency: examples 3/3 (midigenesis_ws), 3/3 (midigenesis_studio_core, 0 skipped), invalid inputs 4/4, schema-only ablation 2/3 (reported, not asserted).
