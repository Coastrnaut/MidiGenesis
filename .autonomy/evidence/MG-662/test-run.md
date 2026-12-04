# MG-662 slot verification

- Revision: 0965ebca7e38434c45b9869722e691404b54a545 (after final merge of main f928ca03)
- Configure: cmake --preset windows-msvc (exit 0); link check line: "MG-662 link check: mg_studio_cli -> mg_core;mg_mcp; midigenesis_studio_core -> mg_studio_cli;mg_core"
- Build: cmake --build --preset windows-msvc-release -j 8 (below normal) exit 0
- Full suite: ctest --preset windows-msvc-release -j 8 (below normal) exit 0, 1244/1244 passed; log full-release-ctest.log sha256 eb74119a7237afe40a3f59b9d1eb0b7c2f0f0506573325a6117e2969baf95c6c
- Named tests (9/9 passed in the full run): named-tests.txt sha256 1172643c5e5a7778cad083c7f199f88827abc5aa61231a1de2af8e31b5338765
- Core-release: skipped (B6, gate covers)
