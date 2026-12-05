# Quickstart: validate the metamorphic relation library

Prerequisites: the slot configured (`cmake --preset windows-msvc`) and built
(`cmake --build --preset windows-msvc-release -j 8`, below-normal priority).

1. Count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_metamorphic_transforms|core\.r6_metamorphic_inverse)"`
   prints `Total Tests: 2`.
2. Run: `ctest --preset windows-msvc-release -R "^(core\.r6_metamorphic_transforms|core\.r6_metamorphic_inverse)" -V`.
   Expected: both pass; the logs end with `r6_metamorphic_transforms_check: OK` and `r6_metamorphic_inverse_check: OK`
   and list per relation the applied / identity / inapplicable counts with reasons.
3. Qt-free proof: the gate builds `windows-msvc-core-release`, where both tests also run (agents skip it, B6).
4. Contract: `docs/lab/engineering/rounds/round6/contracts/metamorphic-relations.md` lists the seven relations, their
   footprints and expectation tables (see [contracts/metamorphic-relations-api.md](contracts/metamorphic-relations-api.md)).
