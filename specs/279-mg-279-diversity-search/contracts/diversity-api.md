# Contract: diversity search API (mg_core, Qt-free)

```cpp
namespace mg::evo {
double descriptorDistance(const Descriptor&, const Descriptor&);
class NoveltyArchive { double novelty(const Descriptor&, const std::vector<Descriptor>& others = {}, std::size_t skip = npos) const; bool consider(const Descriptor&, double); };
class QdGrid { static Result<QdGrid> make(lo, hi, bins); Result<std::size_t> cellOf(const Descriptor&) const; Result<bool> insert(const Descriptor&, double, const std::string&); ... };
CrowdingDecision deterministicCrowding(p1, p2, c1, c2, fp1, fp2, fc1, fc2);
template <class G> Result<DiversityResult<G>> runDiversitySearch(const G& seed, const SearchProblem<G>&, const DiversityConfig&, const std::atomic<bool>* cancel = nullptr);
Result<DescriptorFn> baselineMetricDescriptor(const std::vector<std::string>& ids);
Result<DiversityResult<Composition>> diversitySearchCompositions(const Composition& seed, const DiversityConfig&, const ScoreFn&, const CompositionSearchOptions& = {}, const std::atomic<bool>* cancel = nullptr);
}
```

Guarantees: deterministic per seed when no time budget is set; the evaluation budget is never exceeded; composition
candidates are produced only by MG-277 operators (locks honoured, results validated).
