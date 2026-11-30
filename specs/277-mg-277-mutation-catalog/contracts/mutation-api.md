# Contract: mutation catalog API (mg_core, Qt-free)

```cpp
namespace mg::evo {
const std::vector<MutationOpInfo>& mutationCatalog();          // catalog order = family order, then listing order
std::size_t mutationCatalogSize();                             // >= 50
const MutationOpInfo* findMutationOp(const std::string& id);   // nullptr when unknown
Result<std::pair<Tick, Tick>> resolveMutationRegion(const Composition& c, const MutationTarget& t);
Result<MutationReport> applyMutation(Composition& c, const std::string& opId, const MutationTarget& t, RandomStream& rng);
}
```

Guarantees: deterministic for equal (c, opId, t, rng state); on error `c` is unchanged; on success
`validateComposition(c)` has no errors, locked material is identical, and only material named by the operator's
touch mask on editable notes / chords (or the target track's program / controller events in the region)
changed. Kept notes keep their ids; added notes get fresh ids from `Composition::allocateId`.
