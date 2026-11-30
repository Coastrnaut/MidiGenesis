# Contracts: MG-253

## Library (`midigenesis/generators/semantic_diversity.h`)

```text
semanticDescriptor(notes, context) -> SemanticDescriptor
semanticDistance(a, b) -> [0, 1]          (0 when both empty)
seedSetDistance(A, B) -> [0, 1]           (symmetric mean nearest-neighbour)
semanticClasses(descriptors, mergeBelow) -> number of single-linkage classes
constants: kDiversitySeeds 8, kSemanticMergeDistance 0.10, kOpenMinClasses 4, kOpenMinMeanDistance 0.25, kNearDuplicateDistance 0.20
```

## Registry (`midigenesis/generators/math.h`)

`enum class SeedPolicy { Open, Limited, Independent }`, `seedPolicyName()`, `StrategyInfo::seedPolicy`,
`StrategyInfo::seedPolicyReason`, `GeneratorRegistry::declareSeedPolicy(id, policy, reason)` -> Status
(`registry.unknown`, `registry.bad_policy`).

## Tool (`catalog_tool`)

- `diversity-check <repo root>`: prints `semantic diversity: N strategies, 0 violations, report fresh` on success.
- `diversity-report <repo root>`: writes `docs/catalog/semantic-diversity.md`.
- `diversity-selftest`: prints `diversity selftest: all N defects detected`.

## CLI

`midigenesis catalog <id>` adds `seed_policy=<name>` and, when not open, `seed_policy_reason=<text>`.
