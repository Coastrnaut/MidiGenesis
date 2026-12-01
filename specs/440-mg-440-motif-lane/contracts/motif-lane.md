# Contract: motif lane (Qt-free, `mg::arrange`)

```cpp
MotifLane buildMotifLane(const Composition& song);   // read-only, deterministic
MotifRelation relateToMotif(const MotifDef& m, const std::vector<int>& steps, const std::vector<Tick>& durations, int scaleSize);
```

- Never modifies the song; never persists anything.
- Every tagged note appears in exactly one occurrence; untagged notes never appear.
- A relation is `known` only when one of the supported exact transformations matches; otherwise `known == false` with
  a reason and `label()` beginning "unknown".
