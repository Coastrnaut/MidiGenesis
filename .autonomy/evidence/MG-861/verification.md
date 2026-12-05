# MG-861 (R6-286) final verification
revision: bc7fbdd27d6fb70f8abbf0576f8fcab11ab4e988 (contains main dc710690844282ddb28452379d83c9666498e82d; main merged three times while verifying, last full run on this revision)
date: 2026-12-05

1. cmake --preset windows-msvc -> exit 0
2. cmd //c "start /belownormal /wait /b cmake --build --preset windows-msvc-release -j 8" -> exit 0
3. ctest --preset windows-msvc-release -j 8 --output-on-failure (below-normal) -> exit 0, 1327/1327 passed, no timeouts (no rerun needed); earlier runs on previous merges 1324/1324 and 1326/1326
   log: ctest-full-release.log sha256 c86080779e83b2811462baa5ec3a08657539042961c992184f0fad0571efa8d0
4. switched oracle tests + named tests: ctest-switched.log (20/20) sha256 92d7015cb1c19a8d6e97ebc8ee6ef2f0e032bbebcfae0c6ab4ef828d222eeffe
5. governance/docs: ctest-governance-docs.log (183/183) sha256 b2d9bc8a83de891572d35bda87b75e5489be95ef4065fc3362fa65945673a0a3
6. core-release build/tests: skipped (B6, gate covers)
