# MG-860 (R6-285) evidence index

Revision of the driving tree (after merging main 73a2ec02b): 896cee7ac2bec18b697917e2e77c8c857a4aaa7b
libxml2 for MSVC on this host: not found, so the skip path ran (no download, no install). core-release: skipped (B6, gate covers).

| File | Command / content | Exit | sha256 |
|---|---|---|---|
| named-tests.log | ctest --preset windows-msvc-release -R "^(export\.musicxml_xsd&#124;mcp\.export_musicxml_xsd&#124;governance\.r6_musicxml_xsd_skip_reason)" -j 8 -V (below normal); 1 passed, 2 skipped | 0 | 64d29c013ea533d2106d8c8b5dcfe157ad40a10179815f2e941cfe21ed74809d |
| release-full.log | ctest --preset windows-msvc-release -j 8 (below normal), after merging main; 1329 passed, 2 skipped (the two schema tests), 0 failed of 1331 | 0 | acadf5de31297fd439a1fcc5c57b3669939f61868eab1a8f64794276fa8f473e |
| governance-docs.log | ctest --preset windows-msvc-release -R "^(governance&#124;docs)\." -j 8 before merging main; 192/193: governance.r6_test_lists_per_area failed on the pre-split snapshot, fixed by recording the deliberate removal; green alone and in the full run | 8 | 82cb2c84a0e9aa7ee25893d9a09ebd9c495e3b6fde9a88447822368dbb30663d |
| guard-red.log | ctest -R governance.r6_musicxml_xsd_skip_reason against the old drivers (test-first red) | 8 | e0f1673163ad08f042195f81804a39cc263178a6d00944e271abfb6947ee79be |
| guard-green.log | ctest -R governance.r6_musicxml_xsd_skip_reason after the switch | 0 | bc62173eda3071f0a843fefa8ddfd6bfb43d8e228ffb104021482d49bf9888d2 |
| parity.md | parity record (old MSXML/.NET verdicts, informational xmllint, skip path on this host) | - | 4f5b8071798cbfa9238b783f2206b3ab8b34a7293e83cb51024359c23df9d976 |
| ctest-N-diff.txt | diff of ctest -N names before/after (-export.musicxml_xsd_dotnet, +governance.r6_musicxml_xsd_skip_reason) | - | 166fdeb2f366d253e433e519f187fe200de37a3952befa71b5e38e0736fe97cc |
| old-validator-verdicts.txt | old scripts/validate_musicxml.ps1, both engines, per file | - | 33955c4bc7a8c0f1f98fd5a2d6c8f997e3a42ceb83148d662b35546e503c6001 |
| xmllint-verdicts-informational.txt | MSYS2 xmllint (libxml2 2.15.4) --nonet --schema with a catalog, per file (informational) | - | 42bdf9126f0324f8b2c9c70c868bc659815d49c07480c3c4001e4877d36fdcf9 |
