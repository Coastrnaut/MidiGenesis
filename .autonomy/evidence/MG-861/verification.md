# MG-861 (R6-286) final verification
revision: d45c2a2ca28f57b681209f8420bdb68f1c64ea06 (merge of main 929b91748562a7ee61efedb8a6ce55cdb74cd8ef)
date: 2026-12-05T00:38:45Z

1. cmake --preset windows-msvc -> exit 0
2. cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8" -> exit 0
3. ctest --preset windows-msvc-release -j 8 --output-on-failure (below-normal) -> exit 0, 1324/1324 passed, no timeouts (no rerun needed)
   log: ctest-full-release.log sha256 4dd308ef439f741d28836cdd7d4522c4b47b3c95b681166f0af7dc70545f36a4
4. switched oracle tests + named tests: ctest-switched.log (20/20) sha256 92d7015cb1c19a8d6e97ebc8ee6ef2f0e032bbebcfae0c6ab4ef828d222eeffe
5. governance/docs: ctest-governance-docs.log (183/183) sha256 b2d9bc8a83de891572d35bda87b75e5489be95ef4065fc3362fa65945673a0a3
6. core-release build/tests: skipped (B6, gate covers)
